#define main original_simulator_main
#include "market_sim_v6.cpp"
#undef main

#include <chrono>
#include <algorithm>
#include <iomanip>

using Clock = std::chrono::steady_clock;

int main() {
    Config config;

    vector<Strategy> strategies = {
        Strategy::Fixed,
        Strategy::VolatilityAdjusted,
        Strategy::InventoryAware,
        Strategy::InventoryVolatility,
        Strategy::OrderFlowAware
    };

    // Warm-up: one run per strategy, excluded from measurements.
    for (size_t i = 0; i < strategies.size(); ++i) {
        MarketMaker maker(config, strategies[i],
                          20260908ULL + 1000003ULL * i);
        auto result = maker.run();
    }

    vector<double> timings;
    double totalSeconds = 0.0;

    for (size_t s = 0; s < strategies.size(); ++s) {
        for (int trial = 0; trial < config.trials; ++trial) {
            uint64_t seed = 20260908ULL
                          + 1009ULL * trial
                          + 1000003ULL * s;

            auto start = Clock::now();

            MarketMaker maker(config, strategies[s], seed);
            auto result = maker.run();

            auto end = Clock::now();

            double us = chrono::duration<double, micro>(
                end - start).count();

            timings.push_back(us);
            totalSeconds += us / 1e6;
        }
    }

    sort(timings.begin(), timings.end());

    auto percentile = [&](double p) {
        size_t index = static_cast<size_t>(
            ceil(p * (timings.size() - 1)));
        return timings[index];
    };

    double sum = 0.0;
    for (double t : timings) sum += t;

    double mean = sum / timings.size();
    double median = percentile(0.50);
    double p95 = percentile(0.95);
    double p99 = percentile(0.99);

    cout << fixed << setprecision(3);
    cout << "\n=== C++ MARKET-MAKING PERFORMANCE BENCHMARK ===\n";
    cout << "Strategies: " << strategies.size() << "\n";
    cout << "Trials per strategy: " << config.trials << "\n";
    cout << "Steps per trial: " << config.steps << "\n";
    cout << "Total trials: " << timings.size() << "\n";
    cout << "Total simulated steps: "
         << timings.size() * config.steps << "\n";
    cout << "Total measured runtime (sum): "
         << totalSeconds << " seconds\n";
    cout << "Throughput: "
         << (timings.size() * config.steps) / totalSeconds
         << " steps/second\n";
    cout << "Mean trial latency: " << mean << " us\n";
    cout << "Median trial latency: " << median << " us\n";
    cout << "P95 trial latency: " << p95 << " us\n";
    cout << "P99 trial latency: " << p99 << " us\n";
    cout << "===============================================\n";
}
