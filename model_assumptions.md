# Model assumptions and interpretation

This project is a synthetic Monte Carlo market-making simulator. Price evolution, volatility regimes, signed order flow, fill probabilities, fees and adverse price adjustments are generated or parameterized by the model. They are not calibrated to a specific exchange's order-level data in the supplied baseline.

Execution is stylized: each side can fill probabilistically in full quote-size increments, subject to inventory limits. The model does not simulate queue priority, partial fills, cancellations, market depth or an exchange matching engine.

The reported strategy statistics summarize the supplied simulation run only. In particular, the reported Sharpe uses dollar P&L changes and an annualization convention that is not established by the simulator's abstract time steps. It should not be presented as a conventional annualized live-trading Sharpe.
