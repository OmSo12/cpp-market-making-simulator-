# Day 7 — BTCUSDT Historical Trade Replay

## Dataset
- Calibration: 17 December 2026 UTC
- Held-out: 18 December 2026 UTC
- Calibration observations: 85,637 one-second bars
- Held-out observations: 85,486 one-second bars

## Method
A conservative OHLCV touch-based execution proxy was used to test quoted spreads of 2, 4, 6 and 8 bps. The best spread was selected on calibration data and evaluated on the held-out dataset.

## Calibration results

| Spread | P&L | Fees | Fills |
|---:|---:|---:|---:|
| 2 bps | -525.9312 | 460.3143 | 20,290 |
| 4 bps | -190.9632 | 154.3436 | 6,803 |
| 6 bps | -92.7866 | 62.0808 | 2,735 |
| 8 bps | -50.0822 | 28.8196 | 1,269 |

## Held-out result
- Selected spread: 8 bps
- P&L: -29.4438
- Fees: 29.2120
- Fills: 1,296
- Maximum drawdown: 32.8587
- Final inventory: 0.006

## Interpretation
All tested calibration spreads produced negative P&L. The 8 bps spread had the least negative calibration result and was selected for held-out evaluation. Held-out P&L was also negative.

## Limitations
This is an OHLCV touch-based fill proxy, not actual exchange execution. It does not model queue position, order-book depth, cancellations, or guaranteed fills. Results cover only the two supplied dates and do not establish profitability or generalisation to other periods.
