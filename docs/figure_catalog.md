# Research Figure Catalog — C++ Market-Making Simulator

## Available comparison

`06_strategy_comparison.png` is the strategy-comparison figure generated from the supplied Week 6 summary. It compares mean simulated P&L for the five strategies. It is a model-dependent synthetic result, not a market backtest.

## Requested figures that require additional output

- **Equity curve with confidence band:** current `*_curve_v6.csv` files contain averages across trials at each step. They do not retain trial-level dispersion, so they cannot support a valid confidence band.
- **Inventory distribution:** the same curve files contain average inventory by step, not the cross-trial or terminal inventory distribution.
- **Markout curves:** the simulator does not currently calculate and export post-fill markouts. Its simplified adverse-price adjustment is not a markout series.
- **In-sample versus out-of-sample edge:** the Day 4 evaluation is a separate-seed synthetic holdout under the same simulator and parameters, not a historical holdout market sample.

These figures are intentionally not fabricated from aggregate averages or model assumptions. Future work would need trial-level outputs and an explicit post-fill markout definition.
