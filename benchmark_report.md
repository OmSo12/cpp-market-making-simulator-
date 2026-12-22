# C++ Market-Making Simulator — Performance Benchmark

## Environment
- Hardware: Apple M2
- Architecture: ARM64 (Apple Silicon)
- Compiler: Apple Clang 17.0.0
- Language standard: C++17
- Optimization: -O2
- Warning flags: -Wall -Wextra

## Workload
- Strategies: 5
- Trials per strategy: 50
- Steps per trial: 1,000
- Total trials: 250
- Total simulated steps: 250,000

## Results

| Metric | Result |
|---|---:|
| Runtime | 0.040 seconds |
| Throughput | 6,181,609.302 simulated steps/second |
| Mean trial latency | 161.770 μs |
| Median trial latency | 138.041 μs |
| P95 trial latency | 267.125 μs |
| P99 trial latency | 318.666 μs |

## Methodology
The benchmark executes five simulator strategies over 50 trials of 1,000 steps each. Runtime is measured locally using C++ chrono timing around individual trial executions.

## Limitations
- Results represent one local benchmark run.
- Performance depends on hardware, compiler, optimization settings, system load and workload configuration.
- This is a synthetic simulator benchmark, not live exchange execution.
- Latency figures measure local simulation execution, not market, network, broker or exchange latency.
- Results should not be interpreted as production trading performance.

## Raw Output
See `results/benchmark_results.txt`.
