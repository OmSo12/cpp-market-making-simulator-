# C++ Quantitative Market-Making Simulator

A C++17 Monte Carlo simulator for comparing five stylized market-making quoting strategies under synthetic price, volatility and order-flow dynamics.

> **Research prototype, not a production trading system.** Results are generated from a synthetic model; they are not a historical backtest, live trading record, or evidence of executable profitability.

## Strategies

1. **Fixed Spread** — quotes around the simulated market price using a fixed spread.
2. **Volatility Adjusted** — widens its spread as simulated volatility rises.
3. **Inventory Aware** — adjusts its reservation price based on inventory.
4. **Inventory + Volatility** — combines inventory skew and volatility-sensitive spread adjustment.
5. **Order Flow Aware** — adjusts its reservation price using the model's synthetic signed order flow.

## Model overview

The simulator uses a synthetic geometric price process, a smoothed volatility process with random regime multipliers, and generated signed order flow. Quotes are single-level bid/ask quotes. Fills are probabilistic and occur in full quote-size increments subject to inventory limits. Fees and a stylized adverse price adjustment are applied, and equity is marked to market as cash plus inventory times the simulated market price.

The model does **not** implement a real exchange order book, queue priority, partial fills, cancellations, multi-level depth, or calibrated historical execution dynamics.

## Build and run

Requires a C++17 compiler (for example, `g++` or `clang++`). No third-party C++ libraries are required.

```bash
g++ -std=c++17 -O2 -Wall -Wextra -pedantic src/market_sim_v6.cpp -o market_sim
./market_sim
```

The program runs its built-in assertion-based checks and then runs the strategy simulations. It writes a strategy summary CSV and five strategy curve CSV files to the current working directory. Run it from a separate output directory if you want to keep generated files separate from the source tree.

## Included results

The `results/` directory contains the supplied V6 strategy summary, per-strategy equity/P&L curves, latency sensitivity output, and a Week 5 summary retained for development context. The CSV files are historical outputs supplied with this project; they are not regenerated automatically by the plotting script.

The supplied V6 summary reports 50 trials of 1,000 simulator steps per strategy. In that run, the Volatility Adjusted strategy had the highest reported mean simulated P&L ($6,734.42). These values are model-dependent synthetic simulation results, not live-market performance.

### Interpreting the reported Sharpe statistic

The implementation calculates Sharpe from stepwise **dollar P&L changes** and applies an annualization factor based on 390 observations per day and 252 days per year. The simulator's abstract steps are not established as one-minute observations, so the reported Sharpe should not be interpreted as a conventional annualized live-strategy Sharpe or compared directly with market benchmarks.

## Plotting

The plotting helper in `scripts/plot_strategy_pnl.py` requires Python packages `pandas` and `matplotlib`. Run it from the project root:

```bash
python -m pip install pandas matplotlib
python scripts/plot_strategy_pnl.py
```

It writes `mean_pnl_by_strategy.png` to the current working directory.

## Repository layout

```text
src/       C++17 simulator source
results/   Supplied CSV summaries and simulation curves
scripts/   Plotting helper
```

## Limitations and next steps

- Calibrate fill probabilities, order-flow dynamics, volatility regimes, fees and price impact against suitable market data.
- Add partial fills, order cancellations, queue position, market depth and more realistic matching/execution mechanics.
- Revisit the Sharpe return definition and annualization convention before using it for strategy evaluation.
- Expand tests to cover inventory boundary cases, asymmetric inventory limits, fill accounting and deterministic reproducibility.
- Treat confidence intervals as conditional on this model; they do not account for model misspecification.

## License

No license has been applied. All rights reserved by default unless a license is added explicitly.
