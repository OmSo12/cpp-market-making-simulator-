#define main original_simulator_main
#include "market_sim_v6.cpp"
#undef main

#include <cstdio>

static const int BOOTSTRAP_REPS = 1000;
static const int BLOCK_LENGTH = 20;
static const uint64_t HOLDOUT_SEED_OFFSET = 900000000ULL;

const vector<Strategy> strategies = {
    Strategy::Fixed,
    Strategy::VolatilityAdjusted,
    Strategy::InventoryAware,
    Strategy::InventoryVolatility,
    Strategy::OrderFlowAware
};

uint64_t experimentSeed(Strategy s, int trial, bool holdout = false) {
    int idx = 0;
    switch (s) {
        case Strategy::Fixed: idx = 0; break;
        case Strategy::VolatilityAdjusted: idx = 1; break;
        case Strategy::InventoryAware: idx = 2; break;
        case Strategy::InventoryVolatility: idx = 3; break;
        case Strategy::OrderFlowAware: idx = 4; break;
    }

    return 20260908ULL
         + 1009ULL * trial
         + 1000003ULL * idx
         + (holdout ? HOLDOUT_SEED_OFFSET : 0ULL);
}

double quantile(vector<double> x, double p) {
    sort(x.begin(), x.end());
    if (x.empty()) return 0.0;

    double pos = p * (x.size() - 1);
    size_t lo = static_cast<size_t>(floor(pos));
    size_t hi = min(lo + 1, x.size() - 1);
    double weight = pos - lo;

    return x[lo] * (1.0 - weight) + x[hi] * weight;
}

struct ExperimentResult {
    string experiment;
    string evaluation;
    string strategy;
    double fee;
    int latency;
    int trials;
    int steps;
    double meanPnl;
    double pnlStd;
    double meanSharpe;
    double meanDrawdown;
    double meanFilledQty;
    double meanFees;
    double bootstrapLow;
    double bootstrapHigh;
};

vector<TrialResult> runTrials(
    const Config& config,
    Strategy strategy,
    bool holdout
) {
    vector<TrialResult> output;
    output.reserve(config.trials);

    for (int i = 0; i < config.trials; ++i) {
        MarketMaker maker(
            config,
            strategy,
            experimentSeed(strategy, i, holdout)
        );
        output.push_back(maker.run());
    }

    return output;
}

// Nested moving-block bootstrap:
// 1. Resample trials with replacement.
// 2. Within each selected trial, resample circular contiguous
//    blocks of per-step P&L changes.
// 3. Calculate the mean reconstructed final P&L.
pair<double, double> movingBlockBootstrap(
    const vector<TrialResult>& trials,
    uint64_t seed
) {
    if (trials.empty()) return {0.0, 0.0};

    mt19937_64 rng(seed);
    uniform_int_distribution<int> trialPick(
        0, static_cast<int>(trials.size()) - 1
    );

    vector<double> bootstrapMeans;
    bootstrapMeans.reserve(BOOTSTRAP_REPS);

    const int n = static_cast<int>(trials[0].returns.size());
    if (n == 0) return {0.0, 0.0};

    for (int b = 0; b < BOOTSTRAP_REPS; ++b) {
        double total = 0.0;

        for (size_t selected = 0; selected < trials.size(); ++selected) {
            const auto& path = trials[trialPick(rng)].returns;
            if (path.empty()) continue;

            double pathTotal = 0.0;
            int generated = 0;

            while (generated < n) {
                uniform_int_distribution<int> startPick(
                    0, static_cast<int>(path.size()) - 1
                );
                int start = startPick(rng);

                for (int j = 0;
                     j < BLOCK_LENGTH && generated < n;
                     ++j, ++generated) {
                    pathTotal += path[(start + j) % path.size()];
                }
            }

            total += pathTotal;
        }

        bootstrapMeans.push_back(total / trials.size());
    }

    return {
        quantile(bootstrapMeans, 0.025),
        quantile(bootstrapMeans, 0.975)
    };
}

ExperimentResult evaluate(
    const string& experiment,
    const string& evaluation,
    const Config& config,
    Strategy strategy,
    bool holdout
) {
    vector<TrialResult> trials = runTrials(config, strategy, holdout);

    vector<double> pnls, sharpes, drawdowns, quantities, fees;

    for (const auto& t : trials) {
        pnls.push_back(t.finalPnl);
        sharpes.push_back(t.sharpe);
        drawdowns.push_back(t.maxDrawdown);
        quantities.push_back(static_cast<double>(t.filledQty));
        fees.push_back(t.fees);
    }

    double meanPnl = std::accumulate(pnls.begin(), pnls.end(), 0.0)
                     / pnls.size();

    double variance = 0.0;
    for (double x : pnls)
        variance += (x - meanPnl) * (x - meanPnl);

    double pnlStd = sqrt(variance / pnls.size());

    auto ci = movingBlockBootstrap(
        trials,
        experimentSeed(strategy, 9999, holdout)
    );

    auto average = [](const vector<double>& x) {
        return accumulate(x.begin(), x.end(), 0.0) / x.size();
    };

    return {
        experiment,
        evaluation,
        strategyName(strategy),
        config.fee,
        config.latency,
        config.trials,
        config.steps,
        meanPnl,
        pnlStd,
        average(sharpes),
        average(drawdowns),
        average(quantities),
        average(fees),
        ci.first,
        ci.second
    };
}

void writeHeader(ofstream& out) {
    out << "experiment,evaluation,strategy,fee,latency_ms,"
           "trials,steps,mean_final_pnl,pnl_stddev,mean_sharpe,"
           "mean_max_drawdown,mean_filled_qty,mean_fees,"
           "block_bootstrap_ci_low,block_bootstrap_ci_high\n";
}

void writeRow(ofstream& out, const ExperimentResult& r) {
    out << r.experiment << ","
        << r.evaluation << ","
        << r.strategy << ","
        << r.fee << ","
        << r.latency << ","
        << r.trials << ","
        << r.steps << ","
        << r.meanPnl << ","
        << r.pnlStd << ","
        << r.meanSharpe << ","
        << r.meanDrawdown << ","
        << r.meanFilledQty << ","
        << r.meanFees << ","
        << r.bootstrapLow << ","
        << r.bootstrapHigh << "\n";
}

int main() {
    cout << fixed << setprecision(6);
    cout << "\nDAY 4 — MARKET-MAKING SENSITIVITY EXPERIMENTS\n";

    ofstream consolidated("results/synthetic_heldout_results.csv");
    ofstream feesOut("results/fee_sensitivity.csv");
    ofstream latencyOut("results/latency_sensitivity.csv");

    if (!consolidated || !feesOut || !latencyOut) {
        cerr << "ERROR: Could not open output CSV files.\n";
        return 1;
    }

    writeHeader(consolidated);
    writeHeader(feesOut);
    writeHeader(latencyOut);

    // 1. Fee sensitivity: only fee changes.
    const vector<double> feeScenarios = {
        0.0, 0.00025, 0.0005, 0.00075, 0.001
    };

    cout << "\n[1/3] Fee sensitivity\n";

    for (double fee : feeScenarios) {
        for (Strategy strategy : strategies) {
            Config config;
            config.fee = fee;
            config.latency = 1;

            auto r = evaluate(
                "fee_sensitivity", "synthetic_calibration",
                config, strategy, false
            );

            writeRow(feesOut, r);
            writeRow(consolidated, r);
        }

        cout << "Completed fee scenario: " << fee << "\n";
    }

    // 2. Latency sensitivity: every integer from 1 to 50.
    cout << "\n[2/3] Latency sensitivity\n";

    for (int latency = 1; latency <= 50; ++latency) {
        for (Strategy strategy : strategies) {
            Config config;
            config.fee = 0.0005;
            config.latency = latency;

            auto r = evaluate(
                "latency_sensitivity", "synthetic_calibration",
                config, strategy, false
            );

            writeRow(latencyOut, r);
            writeRow(consolidated, r);
        }

        if (latency % 10 == 0)
            cout << "Completed latency: " << latency << " ms\n";
    }

    // 3. Separate synthetic holdout: independent seed set.
    cout << "\n[3/3] Synthetic held-out evaluation\n";

    for (Strategy strategy : strategies) {
        Config config;
        config.fee = 0.0005;
        config.latency = 1;

        auto r = evaluate(
            "synthetic_holdout", "separate_seed_set",
            config, strategy, true
        );

        writeRow(consolidated, r);
        cout << "Completed holdout: " << strategyName(strategy) << "\n";
    }

    consolidated.close();
    feesOut.close();
    latencyOut.close();

    cout << "\nAll experiments finished.\n";
    cout << "Bootstrap replicates: " << BOOTSTRAP_REPS << "\n";
    cout << "Moving block length: " << BLOCK_LENGTH << " steps\n";
    cout << "Outputs written to results/.\n";

    return 0;
}
