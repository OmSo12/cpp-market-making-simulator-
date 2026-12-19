#include <algorithm>

#include <cassert>

#include <cmath>

#include <fstream>

#include <iomanip>

#include <iostream>

#include <numeric>

#include <random>

#include <string>

#include <vector>

using namespace std;

// ============================================================

// QUANTITATIVE MARKET-MAKING ENGINE

// C++17 / no external libraries

// ============================================================

enum class Strategy {

    Fixed,

    VolatilityAdjusted,

    InventoryAware,

    InventoryVolatility,

    OrderFlowAware

};

string strategyName(Strategy s) {

    switch (s) {

        case Strategy::Fixed:              return "A_FixedSpread";

        case Strategy::VolatilityAdjusted: return "B_VolAdjusted";

        case Strategy::InventoryAware:     return "C_InventoryAware";

        case Strategy::InventoryVolatility:return "D_InventoryVol";

        case Strategy::OrderFlowAware:     return "E_OrderFlowAware";

    }

    return "Unknown";

}

string shortName(Strategy s) {

    switch (s) {

        case Strategy::Fixed:               return "Fixed Spread";

        case Strategy::VolatilityAdjusted:  return "Volatility Adjusted";

        case Strategy::InventoryAware:      return "Inventory Aware";

        case Strategy::InventoryVolatility: return "Inventory + Volatility";

        case Strategy::OrderFlowAware:      return "Order Flow Aware";

    }

    return "Unknown";

}

// ------------------------------------------------------------

// CONFIGURATION

// ------------------------------------------------------------

struct Config {

    double initialPrice = 100.0;

    double spread = 0.04;

    double fee = 0.0005;

    double baseVol = 0.0008;

    double volOfVol = 0.00015;

    int steps = 1000;

    int trials = 50;

    int quoteSize = 250;

    int minInventory = -1000;

    int maxInventory = 1000;

    int latency = 1;

};

// ------------------------------------------------------------

// MARKET / ORDER / POSITION DATA

// ------------------------------------------------------------

struct MarketState {

    double price = 100.0;

    double volatility = 0.0008;

    double orderFlow = 0.0;

};

struct Quote {

    double bid = 0.0;

    double ask = 0.0;

    int bidSize = 0;

    int askSize = 0;

};

struct Position {

    double cash = 0.0;

    int inventory = 0;

    double fees = 0.0;

    double equity(double fairValue) const {

        return cash + inventory * fairValue;

    }

};

// ------------------------------------------------------------

// RESULTS

// ------------------------------------------------------------

struct TrialResult {

    vector<double> pnl;

    vector<double> inventory;

    vector<double> drawdown;

    vector<double> returns;

    double finalPnl = 0.0;

    double maxDrawdown = 0.0;

    double sharpe = 0.0;

    double fees = 0.0;

    long long filledQty = 0;

    double fairValue = 0.0;

    double bid = 0.0;

    double ask = 0.0;

    int finalInventory = 0;

};

struct AggregateResult {

    double meanPnl = 0.0;

    double pnlStd = 0.0;

    double sharpe = 0.0;

    double avgMaxDD = 0.0;

    double avgFills = 0.0;

    double avgFees = 0.0;

    double ciLow = 0.0;

    double ciHigh = 0.0;

    double q05 = 0.0;

    double q25 = 0.0;

    double median = 0.0;

    double q75 = 0.0;

    double q95 = 0.0;

};

// ------------------------------------------------------------

// STATISTICS

// ------------------------------------------------------------

double clampValue(double x, double lo, double hi) {

    return max(lo, min(hi, x));

}

double mean(const vector<double>& v) {

    if (v.empty()) return 0.0;

    return accumulate(v.begin(), v.end(), 0.0) / v.size();

}

double standardDeviation(const vector<double>& v) {

    if (v.size() < 2) return 0.0;

    double m = mean(v);

    double sum = 0.0;

    for (double x : v)

        sum += (x - m) * (x - m);

    return sqrt(sum / (v.size() - 1));

}

double percentile(vector<double> v, double p) {

    if (v.empty()) return 0.0;

    sort(v.begin(), v.end());

    double pos = (v.size() - 1) * p;

    size_t left = static_cast<size_t>(floor(pos));

    size_t right = static_cast<size_t>(ceil(pos));

    if (left == right) return v[left];

    double w = pos - left;

    return v[left] + (v[right] - v[left]) * w;

}

double calculateSharpe(const vector<double>& returns) {

    double sigma = standardDeviation(returns);

    if (sigma < 1e-12) return 0.0;

    // Same intraday annualisation convention used in Week 5.

    return (mean(returns) / sigma) * sqrt(390.0 * 252.0);

}

// ------------------------------------------------------------

// MARKET MAKER

// ------------------------------------------------------------

class MarketMaker {

private:

    Config config;

    Strategy strategy;

    mt19937_64 rng;

    normal_distribution<double> normal{0.0, 1.0};

    uniform_real_distribution<double> uniform{0.0, 1.0};

    MarketState market;

    Position position;

    Quote quote;

    void updateMarket() {

        market.volatility = clampValue(

            0.97 * market.volatility +

            0.03 * (

                config.baseVol +

                fabs(normal(rng)) * config.volOfVol

            ),

            0.0002,

            0.004

        );

        double regime = 1.0;

        double r = uniform(rng);

        if (r < 0.02)

            regime = 2.5;

        else if (r > 0.98)

            regime = 0.45;

        market.volatility *= regime;

        // Synthetic signed order flow.

        market.orderFlow = tanh(normal(rng) * 0.65);

        market.price = max(

            0.01,

            market.price * exp(

                market.volatility * normal(rng) +

                0.35 * market.volatility * market.orderFlow

            )

        );

    }

    double reservationPrice() const {

        double reservation = market.price;

        // C/D: inventory skew.

        if (strategy == Strategy::InventoryAware ||

            strategy == Strategy::InventoryVolatility) {

            reservation -= position.inventory * 0.00004;

        }

        // E: order-flow skew.

        if (strategy == Strategy::OrderFlowAware) {

            reservation += market.orderFlow * 0.01;

        }

        return reservation;

    }

    double quoteSpread() const {

        double s = config.spread;

        // B/D: volatility-adjusted spread.

        if (strategy == Strategy::VolatilityAdjusted ||

            strategy == Strategy::InventoryVolatility) {

            s += 35.0 * market.volatility;

        }

        // Small inventory-risk widening for all strategies.

        s += fabs(position.inventory) * 0.000002;

        return s;

    }

    void makeQuote() {

        double reservation = reservationPrice();

        double spread = quoteSpread();

        quote.bid = reservation - spread / 2.0;

        quote.ask = reservation + spread / 2.0;

        quote.bidSize =

            position.inventory < config.maxInventory

                ? config.maxInventory - position.inventory

                : 0;

        quote.askSize =

            position.inventory > config.minInventory

                ? config.maxInventory + position.inventory

                : 0;

        quote.bidSize = min(quote.bidSize, config.quoteSize);

        quote.askSize = min(quote.askSize, config.quoteSize);

    }

    double fillProbability(bool incomingBuyer) const {

        double spreadRatio =

            config.spread > 0.0

                ? quoteSpread() / config.spread

                : 1.0;

        double p =

            0.55

            - 0.12 * (spreadRatio - 1.0)

            - 0.035 * config.latency

            + 18.0 * market.volatility;

        // Positive flow = stronger buying pressure.

        if (incomingBuyer)

            p += 0.08 * market.orderFlow;

        else

            p -= 0.08 * market.orderFlow;

        return clampValue(p, 0.0, 0.95);

    }

    void execute(TrialResult& result) {

        bool canBuy =

            position.inventory + config.quoteSize <=

            config.maxInventory;

        bool canSell =

            position.inventory - config.quoteSize >=

            config.minInventory;

        // Incoming seller hits our bid.

        bool buyFill =

            canBuy && uniform(rng) < fillProbability(false);

        // Incoming buyer hits our ask.

        bool sellFill =

            canSell && uniform(rng) < fillProbability(true);

        if (buyFill) {

            double fee = config.quoteSize * config.fee;

            position.cash -= quote.bid * config.quoteSize;

            position.cash -= fee;

            position.inventory += config.quoteSize;

            position.fees += fee;

            result.filledQty += config.quoteSize;

            // Small adverse price impact.

            market.price *= (1.0 - 0.10 * market.volatility);

        }

        if (sellFill) {

            double fee = config.quoteSize * config.fee;

            position.cash += quote.ask * config.quoteSize;

            position.cash -= fee;

            position.inventory -= config.quoteSize;

            position.fees += fee;

            result.filledQty += config.quoteSize;

            // Small adverse price impact.

            market.price *= (1.0 + 0.10 * market.volatility);

        }

    }

public:

    MarketMaker(

        const Config& cfg,

        Strategy s,

        uint64_t seed

    )

        : config(cfg),

          strategy(s),

          rng(seed),

          market{cfg.initialPrice, cfg.baseVol, 0.0} {}

    TrialResult run() {

        TrialResult result;

        result.pnl.reserve(config.steps);

        result.inventory.reserve(config.steps);

        result.drawdown.reserve(config.steps);

        result.returns.reserve(config.steps);

        double previousEquity = 0.0;

        double peakEquity = 0.0;

        for (int step = 0; step < config.steps; ++step) {

            updateMarket();

            makeQuote();

            execute(result);

            double equity =

                position.equity(market.price);

            double pnlChange =

                equity - previousEquity;

            previousEquity = equity;

            peakEquity = max(peakEquity, equity);

            double drawdown =

                peakEquity - equity;

            result.pnl.push_back(equity);

            result.returns.push_back(pnlChange);

            result.inventory.push_back(position.inventory);

            result.drawdown.push_back(drawdown);

            result.maxDrawdown =

                max(result.maxDrawdown, drawdown);

        }

        result.finalPnl = previousEquity;

        result.sharpe = calculateSharpe(result.returns);

        result.fees = position.fees;

        result.fairValue = market.price;

        result.bid = quote.bid;

        result.ask = quote.ask;

        result.finalInventory = position.inventory;

        return result;

    }

};

// ------------------------------------------------------------

// RESEARCH ENGINE

// ------------------------------------------------------------

class ResearchEngine {

private:

    Config config;

    static int indexOf(Strategy s) {

        switch (s) {

            case Strategy::Fixed:               return 0;

            case Strategy::VolatilityAdjusted:  return 1;

            case Strategy::InventoryAware:      return 2;

            case Strategy::InventoryVolatility: return 3;

            case Strategy::OrderFlowAware:      return 4;

        }

        return 0;

    }

    uint64_t seedFor(Strategy s, int trial) const {

        return 20260908ULL

             + 1009ULL * trial

             + 1000003ULL * indexOf(s);

    }

public:

    explicit ResearchEngine(const Config& cfg)

        : config(cfg) {}

    vector<TrialResult> run(

        Strategy strategy,

        int numberOfTrials = -1

    ) const {

        if (numberOfTrials < 0)

            numberOfTrials = config.trials;

        vector<TrialResult> results;

        results.reserve(numberOfTrials);

        for (int i = 0; i < numberOfTrials; ++i) {

            MarketMaker maker(

                config,

                strategy,

                seedFor(strategy, i)

            );

            results.push_back(maker.run());

        }

        return results;

    }

    AggregateResult aggregate(

        const vector<TrialResult>& trials

    ) const {

        AggregateResult a;

        if (trials.empty())

            return a;

        vector<double> pnl, sharpes, dd, fills, fees;

        for (const auto& t : trials) {

            pnl.push_back(t.finalPnl);

            sharpes.push_back(t.sharpe);

            dd.push_back(t.maxDrawdown);

            fills.push_back(static_cast<double>(t.filledQty));

            fees.push_back(t.fees);

        }

        a.meanPnl = mean(pnl);

        a.pnlStd = standardDeviation(pnl);

        a.sharpe = mean(sharpes);

        a.avgMaxDD = mean(dd);

        a.avgFills = mean(fills);

        a.avgFees = mean(fees);

        double se =

            a.pnlStd / sqrt(static_cast<double>(pnl.size()));

        a.ciLow = a.meanPnl - 1.96 * se;

        a.ciHigh = a.meanPnl + 1.96 * se;

        a.q05 = percentile(pnl, 0.05);

        a.q25 = percentile(pnl, 0.25);

        a.median = percentile(pnl, 0.50);

        a.q75 = percentile(pnl, 0.75);

        a.q95 = percentile(pnl, 0.95);

        return a;

    }

};

// ------------------------------------------------------------

// CSV

// ------------------------------------------------------------

void saveCurve(

    const string& fileName,

    const vector<TrialResult>& trials

) {

    ofstream out(fileName);

    out << "step,pnl,inventory,drawdown\n";

    if (trials.empty())

        return;

    for (size_t step = 0;

         step < trials[0].pnl.size();

         ++step) {

        double pnl = 0.0;

        double inventory = 0.0;

        double dd = 0.0;

        for (const auto& t : trials) {

            pnl += t.pnl[step];

            inventory += t.inventory[step];

            dd += t.drawdown[step];

        }

        double n = static_cast<double>(trials.size());

        out << step + 1 << ","

            << pnl / n << ","

            << inventory / n << ","

            << dd / n << "\n";

    }

}

void saveSummary(

    const vector<Strategy>& strategies,

    const vector<AggregateResult>& results

) {

    ofstream out("week6_summary.csv");

    out << "strategy,mean_pnl,pnl_stddev,sharpe,"

           "avg_max_drawdown,mean_filled_qty,mean_fees,"

           "ci_low,ci_high,q05,q25,median,q75,q95\n";

    for (size_t i = 0; i < strategies.size(); ++i) {

        const auto& a = results[i];

        out << strategyName(strategies[i]) << ","

            << a.meanPnl << ","

            << a.pnlStd << ","

            << a.sharpe << ","

            << a.avgMaxDD << ","

            << a.avgFills << ","

            << a.avgFees << ","

            << a.ciLow << ","

            << a.ciHigh << ","

            << a.q05 << ","

            << a.q25 << ","

            << a.median << ","

            << a.q75 << ","

            << a.q95 << "\n";

    }

}

// ------------------------------------------------------------

// DASHBOARD

// ------------------------------------------------------------

void printDashboard(

    Strategy strategy,

    const TrialResult& live,

    const AggregateResult& research

) {

    cout << "\n";

    cout << "+----------------------------------------------------------+\n";

    cout << "|                 MARKET MAKING ENGINE                     |\n";

    cout << "+----------------------------------------------------------+\n";

    cout << "| Strategy     : " << left

         << setw(40) << shortName(strategy) << "|\n";

    cout << "| Fair Value   : $" << right

         << setw(37) << fixed << setprecision(4)

         << live.fairValue << " |\n";

    cout << "| Bid          : $" << setw(37) << live.bid << " |\n";

    cout << "| Ask          : $" << setw(37) << live.ask << " |\n";

    cout << "| Inventory    : " << setw(38)

         << live.finalInventory << " |\n";

    cout << "| P&L          : $" << setw(37)

         << live.finalPnl << " |\n";

    cout << "+----------------------------------------------------------+\n";

    cout << "| RESEARCH METRICS                                         |\n";

    cout << "+----------------------------------------------------------+\n";

    cout << "| Mean P&L     : $" << setw(37)

         << research.meanPnl << " |\n";

    cout << "| Sharpe       : " << setw(38)

         << research.sharpe << " |\n";

    cout << "| Avg Max DD   : $" << setw(37)

         << research.avgMaxDD << " |\n";

    cout << "| Mean Fills   : " << setw(38)

         << research.avgFills << " |\n";

    cout << "| Mean Fees    : $" << setw(37)

         << research.avgFees << " |\n";

    cout << "| 95% CI       : [" << research.ciLow

         << ", " << research.ciHigh << "]\n";

    cout << "+----------------------------------------------------------+\n";

    cout << "| ORDER BOOK                                               |\n";

    cout << "+----------------------------------------------------------+\n";

    cout << "|                         ASK $" << live.ask << "\n";

    cout << "|                              |\n";

    cout << "|                       FAIR $" << live.fairValue << "\n";

    cout << "|                              |\n";

    cout << "|                         BID $" << live.bid << "\n";

    cout << "+----------------------------------------------------------+\n";

}

void printPnlGraph(const TrialResult& t) {

    cout << "\nP&L GRAPH\n";

    cout << "------------------------------------------------------------\n";

    if (t.pnl.empty())

        return;

    const int width = 60;

    const int height = 12;

    vector<double> sample(width);

    for (int i = 0; i < width; ++i) {

        size_t index =

            static_cast<size_t>(

                (static_cast<double>(i) / (width - 1))

                * (t.pnl.size() - 1)

            );

        sample[i] = t.pnl[index];

    }

    double lo = *min_element(sample.begin(), sample.end());

    double hi = *max_element(sample.begin(), sample.end());

    if (fabs(hi - lo) < 1e-12)

        hi = lo + 1.0;

    for (int row = height - 1; row >= 0; --row) {

        for (int col = 0; col < width; ++col) {

            int point =

                static_cast<int>(

                    ((sample[col] - lo) / (hi - lo))

                    * (height - 1)

                );

            cout << (point == row ? '*' : ' ');

        }

        cout << '\n';

    }

    cout << string(width, '-') << "\n";

}

// ------------------------------------------------------------

// UNIT TESTS

// ------------------------------------------------------------

void runUnitTests() {

    cout << "\nRunning unit tests...\n";

    assert(clampValue(-1, 0, 10) == 0);

    assert(clampValue(5, 0, 10) == 5);

    assert(clampValue(11, 0, 10) == 10);

    assert(fabs(mean({1.0, 2.0, 3.0}) - 2.0) < 1e-12);

    assert(

        fabs(percentile({1.0, 2.0, 3.0, 4.0}, 0.5) - 2.5)

        < 1e-12

    );

    assert(

        strategyName(Strategy::Fixed) == "A_FixedSpread"

    );

    Config testConfig;

    testConfig.steps = 20;

    testConfig.trials = 2;

    MarketMaker testMaker(

        testConfig,

        Strategy::InventoryAware,

        42

    );

    TrialResult result = testMaker.run();

    assert(result.pnl.size() == 20);

    assert(result.inventory.size() == 20);

    assert(result.drawdown.size() == 20);

    assert(result.returns.size() == 20);

    assert(result.maxDrawdown >= 0.0);

    assert(result.fees >= 0.0);

    cout << "All unit tests PASSED.\n";

}

// ------------------------------------------------------------

// MAIN

// ------------------------------------------------------------

int main() {

    cout << "\n";

    cout << "============================================================\n";

    cout << " QUANTITATIVE MARKET-MAKING ENGINE\n";

    cout << "============================================================\n";

    runUnitTests();

    Config config;

    vector<Strategy> strategies = {

        Strategy::Fixed,

        Strategy::VolatilityAdjusted,

        Strategy::InventoryAware,

        Strategy::InventoryVolatility,

        Strategy::OrderFlowAware

    };

    ResearchEngine engine(config);

    vector<AggregateResult> results;

    cout << "\nConfiguration\n";

    cout << "------------------------------------------------------------\n";

    cout << "Trials          : " << config.trials << "\n";

    cout << "Steps/trial     : " << config.steps << "\n";

    cout << "Initial price   : $" << config.initialPrice << "\n";

    cout << "Base spread     : $" << config.spread << "\n";

    cout << "Quote size      : " << config.quoteSize << "\n";

    cout << "Inventory limit : ["

         << config.minInventory << ", "

         << config.maxInventory << "]\n";

    // --------------------------------------------------------

    // Research

    // --------------------------------------------------------

    for (Strategy s : strategies) {

        cout << "\nRunning " << strategyName(s) << "...\n";

        auto trials = engine.run(s);

        auto aggregate = engine.aggregate(trials);

        results.push_back(aggregate);

        saveCurve(

            strategyName(s) + "_curve_v6.csv",

            trials

        );

        cout << "Mean P&L   : $"

             << fixed << setprecision(2)

             << aggregate.meanPnl << "\n";

        cout << "Sharpe     : "

             << aggregate.sharpe << "\n";

        cout << "Avg Max DD : $"

             << aggregate.avgMaxDD << "\n";

    }

    saveSummary(strategies, results);

    // --------------------------------------------------------

    // Leaderboard

    // --------------------------------------------------------

    vector<size_t> order(strategies.size());

    iota(order.begin(), order.end(), 0);

    sort(

        order.begin(),

        order.end(),

        [&](size_t a, size_t b) {

            return results[a].sharpe > results[b].sharpe;

        }

    );

    cout << "\n============================================================\n";

    cout << " STRATEGY LEADERBOARD (SHARPE)\n";

    cout << "============================================================\n";

    cout << left

         << setw(25) << "Strategy"

         << setw(15) << "Mean P&L"

         << setw(12) << "Sharpe"

         << setw(15) << "Avg Max DD\n";

    cout << string(67, '-') << "\n";

    for (size_t i : order) {

        cout << left

             << setw(25) << shortName(strategies[i])

             << setw(15) << fixed << setprecision(2)

             << results[i].meanPnl

             << setw(12) << results[i].sharpe

             << setw(15) << results[i].avgMaxDD

             << "\n";

    }

    // --------------------------------------------------------

    // Final dashboard uses the best Sharpe strategy.

    // --------------------------------------------------------

    size_t best = order.front();

    MarketMaker dashboardMaker(

        config,

        strategies[best],

        999999ULL

    );

    TrialResult dashboardTrial =

        dashboardMaker.run();

    printDashboard(

        strategies[best],

        dashboardTrial,

        results[best]

    );

    printPnlGraph(dashboardTrial);

    cout << "\n============================================================\n";

    cout << " WEEK 6 COMPLETE\n";

    cout << "============================================================\n";

    cout << "Generated:\n";

    cout << "  week6_summary.csv\n";

    cout << "  5 strategy curve CSV files\n";

    cout << "  unit-test validation\n";

    cout << "  strategy leaderboard\n";

    cout << "  final terminal dashboard\n";

    cout << "  ASCII P&L graph\n";

    cout << "\nBest strategy by Sharpe: "

         << shortName(strategies[best]) << "\n";

    return 0;

}
