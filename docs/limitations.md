# Research Limitations — C++ Market-Making Engine

## 1. Historical Data Coverage
- The current C++ simulator uses a configurable synthetic market environment with 1,000 simulation steps and 50 trials in the recorded baseline.
- A separate BTCUSDT Binance USD-M Futures aggregate-trade dataset was audited for 17 and 18 December 2026.
- The audited dataset contains aggregate trades, not historical Level 2 order-book snapshots.
- The C++ simulation has not been established as a direct replay of this BTCUSDT dataset.

## 2. Market-Regime Dependence
- Simulated volatility and order-flow conditions influence fill probabilities and strategy behaviour.
- The baseline does not establish performance across a sufficiently broad set of real market regimes, including prolonged high volatility, low liquidity, trending markets, and market stress.
- Strategy rankings may change under different market conditions and parameter settings.

## 3. Transaction Costs
- The simulator includes a configured fee parameter of 0.0005 and deducts fees on simulated fills.
- The configured spread is 0.04 in the simulator's price units.
- The model applies a simplified adverse price adjustment after fills.
- These assumptions are not a calibrated model of actual exchange fees, bid-ask spreads, market impact, or slippage.
- Net performance should therefore be interpreted in the context of the simulator's cost assumptions.

## 4. Execution and Fill Uncertainty
- Fills are probabilistic rather than guaranteed.
- Fill probability depends on quoted spread, configured latency, market volatility, and order flow, and is capped at 0.95.
- The simulator does not establish realistic queue priority, order-book depth, cancellation behaviour, or exchange matching-engine execution.
- The audited aggregate-trade dataset does not provide historical queue position or guaranteed fill information.
- Simulated fills must not be presented as evidence of live execution quality.

## 5. Multiple Testing and Strategy Selection
- The baseline compares five market-making strategies.
- Repeated trials and strategy comparisons can create selection bias if the best-performing strategy is selected using the same results used to evaluate it.
- The current baseline results do not by themselves establish statistical significance or robust superiority over alternative strategies.
- Independent evaluation across additional scenarios and held-out data is required.

## 6. Generalisability
- Results depend on the simulator's parameters, synthetic market dynamics, quote sizes, inventory limits, latency assumptions, and fill-probability model.
- Performance cannot automatically be generalised to BTCUSDT live trading, other cryptocurrency pairs, equities, futures, or different exchanges.
- Further validation using realistic order-book data, calibrated execution assumptions, and additional market periods is required.

## Conclusion
The C++ Market-Making Engine provides a controlled simulation for comparing strategy behaviour under specified assumptions. Its results are simulation evidence, not proof of live profitability or execution quality. Conclusions should remain limited to the tested configurations and scenarios.
