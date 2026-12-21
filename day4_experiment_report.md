# Day 4 — Market-Making Sensitivity and Synthetic Holdout Report

## 1. Executive summary

This report documents fee sensitivity, latency sensitivity, and a separate-seed synthetic evaluation of the five market-making strategies in the C++ Monte Carlo simulator.

All experiments use the simulator's synthetic market-generation and execution assumptions. The results are not historical BTCUSDT execution results and do not establish live-market profitability.

## 2. Experimental setup

- Strategies: Fixed Spread, Volatility Adjusted, Inventory Aware, Inventory + Volatility, and Order Flow Aware.
- Trials per configuration: 50.
- Steps per trial: 1,000.
- Baseline fee rate: 0.0005.
- Baseline latency: 1 ms.
- Fee scenarios: 0, 0.00025, 0.0005, 0.00075, and 0.001.
- Latency scenarios: every integer from 1 ms through 50 ms.
- Synthetic holdout: separate deterministic seed set using a fixed seed offset.
- Bootstrap replications: 1,000.
- Moving-block length: 20 simulation steps.

The same strategy/trial seed construction is used across fee and latency parameter scenarios to make parameter comparisons more controlled. The synthetic holdout uses a separate seed set, but retains the same model and parameter assumptions.

## 3. Fee sensitivity

Fixed Spread strategy results:

| Fee rate | Mean final P&L | Mean fees |
|---:|---:|---:|
| 0.00000 | 4,175.02 | 0.00 |
| 0.00025 | 4,111.89 | 63.13 |
| 0.00050 | 4,048.76 | 126.26 |
| 0.00075 | 3,985.63 | 189.39 |
| 0.00100 | 3,922.50 | 252.51 |

Mean P&L declined as the fee rate increased. Across the tested range, mean P&L decreased by approximately 252.52.

These fee rates are scenario assumptions for sensitivity testing. They are not represented as verified exchange or broker fee schedules.

## 4. Latency sensitivity

Fixed Spread strategy results:

| Latency | Mean final P&L | Mean Sharpe |
|---:|---:|---:|
| 1 ms | 4,048.76 | 14.263 |
| 5 ms | 2,976.49 | 9.575 |
| 10 ms | 2,620.85 | 8.790 |
| 20 ms | 26.69 | 0.385 |
| 30 ms | 0.00 | 0.000 |
| 40 ms | 0.00 | 0.000 |
| 50 ms | 0.00 | 0.000 |

The simulator's fill-probability function directly penalizes latency. The results therefore demonstrate sensitivity to the model's latency assumption, not an empirically estimated relationship between real exchange latency and execution performance.

The full experiment evaluates all integer latency values from 1 to 50 ms for all five strategies.

## 5. Separate-seed synthetic holdout

Baseline configuration: fee rate 0.0005 and latency 1 ms.

| Strategy | Mean P&L | Mean Sharpe | Mean max drawdown | Mean fees | Bootstrap 95% interval |
|---|---:|---:|---:|---:|---:|
| Fixed Spread | 4,432.22 | 15.168 | 2,524.43 | 126.10 | [3,133.76, 5,801.37] |
| Volatility Adjusted | 6,572.44 | 21.626 | 2,329.65 | 91.46 | [5,387.16, 7,707.55] |
| Inventory Aware | 4,197.51 | 14.521 | 2,589.59 | 126.93 | [2,950.84, 5,464.08] |
| Inventory + Volatility | 6,202.13 | 20.888 | 2,249.33 | 91.95 | [5,031.73, 7,380.33] |
| Order Flow Aware | 4,036.95 | 14.168 | 2,513.39 | 126.72 | [2,879.10, 5,194.51] |

Volatility Adjusted produced the highest mean P&L in this synthetic holdout, followed by Inventory + Volatility.

This is a comparison under a separate random seed set, not an independent historical test. The same simulator model, strategy logic, and baseline parameters are retained.

## 6. Bootstrap methodology

Confidence intervals were estimated using 1,000 nested moving-block bootstrap replications:

1. Trials were sampled with replacement.
2. Within each selected trial, contiguous circular blocks of 20 per-step P&L changes were sampled.
3. Blocks were concatenated until the original path length was reached.
4. Reconstructed trial P&Ls were averaged to form a bootstrap replicate.
5. The 2.5th and 97.5th percentiles were reported as the 95% interval.

The intervals are conditional on the simulator and the chosen bootstrap design. They do not capture model misspecification, real-market regime uncertainty, or execution uncertainty absent from the simulator.

## 7. Data and model limitations

- The simulator generates synthetic price paths, volatility and order flow.
- The Binance BTCUSDT aggregate-trade dataset previously audited is not replayed by these experiments.
- Aggregate trades do not provide historical Level 2 order-book depth, queue position, cancellations, or guaranteed execution fills.
- The execution model uses simplified probabilistic full-size fills.
- The fill-probability function is parameterized rather than calibrated against verified order-level execution data.
- Fees and adverse price adjustments are simplified model assumptions.
- Latency is represented as a direct parameter in the fill-probability function, not a measured end-to-end exchange latency process.
- The synthetic holdout uses different random seeds but does not represent a new instrument, historical period, or market regime.
- The bootstrap intervals quantify variability under the simulated paths and the stated resampling procedure only.
- Sharpe values are the simulator's reported metric; no independent annualization convention or live performance interpretation is asserted.
- Results do not establish profitability after real exchange fees, slippage, market impact, funding, operational costs, or actual execution constraints.

## 8. Output files

- `results/fee_sensitivity.csv` — 25 fee-sensitivity observations.
- `results/latency_sensitivity.csv` — 250 latency-sensitivity observations.
- `results/synthetic_heldout_results.csv` — original combined experiment output, including the five synthetic holdout observations.
- `results/day4_experiment_results.csv` — consolidated dataset with 280 observations.
- `src/sensitivity_analysis.cpp` — separate experiment implementation.

## 9. Conclusion

The fee and latency experiments show that the simulated strategy outcomes are sensitive to transaction costs and the model's latency penalty. The separate-seed synthetic evaluation ranks Volatility Adjusted highest by mean P&L under the tested baseline configuration.

These findings are useful as controlled simulator diagnostics. They are not evidence of historical BTCUSDT execution performance or a deployable trading edge. Further work would require an independently specified market-data replay and a more realistic execution model with order-book depth, queue dynamics, partial fills, cancellations, and calibrated costs.
