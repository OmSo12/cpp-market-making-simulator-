
import csv
import math
from pathlib import Path

CAL = Path("results/btcusdt_calibration_1s.csv")
TEST = Path("results/btcusdt_heldout_1s.csv")
OUT = Path("results")
FEE = 0.0005
QUOTE_QTY = 0.001
MAX_INV = 0.01
PARTICIPATION = 0.01
SPREADS_BPS = [2, 4, 6, 8]

def load(path):
    with path.open() as f:
        return list(csv.DictReader(f))

def replay(rows, spread_bps):
    half = spread_bps / 10000 / 2
    cash = 0.0
    inventory = 0.0
    fees = 0.0
    fills = 0
    equity_curve = []
    previous_mid = None

    for r in rows:
        o = float(r["open"])
        h = float(r["high"])
        l = float(r["low"])
        c = float(r["close"])
        buy_vol = float(r["buy_volume"])
        sell_vol = float(r["sell_volume"])

        mid = previous_mid if previous_mid is not None else o
        bid = mid * (1 - half)
        ask = mid * (1 + half)

        # Conservative proxy: require the observed candle to touch
        # our quote and cap fills to 1% of aggressor-side volume.
        if l <= bid and inventory + QUOTE_QTY <= MAX_INV:
            qty = min(QUOTE_QTY, sell_vol * PARTICIPATION)
            if qty > 0:
                cash -= bid * qty
                fee = bid * qty * FEE
                cash -= fee
                fees += fee
                inventory += qty
                fills += 1

        if h >= ask and inventory - QUOTE_QTY >= -MAX_INV:
            qty = min(QUOTE_QTY, buy_vol * PARTICIPATION)
            if qty > 0:
                cash += ask * qty
                fee = ask * qty * FEE
                cash -= fee
                fees += fee
                inventory -= qty
                fills += 1

        equity_curve.append(cash + inventory * c)
        previous_mid = c

    final_equity = equity_curve[-1] if equity_curve else 0
    peak = -float("inf")
    max_dd = 0.0
    for x in equity_curve:
        peak = max(peak, x)
        max_dd = max(max_dd, peak - x)

    return {
        "spread_bps": spread_bps,
        "pnl": final_equity,
        "fees": fees,
        "fills": fills,
        "final_inventory": inventory,
        "max_drawdown": max_dd,
    }

def main():
    OUT.mkdir(exist_ok=True)
    calibration = load(CAL)
    heldout = load(TEST)

    cal_results = [replay(calibration, s) for s in SPREADS_BPS]
    best = max(cal_results, key=lambda x: x["pnl"])
    held_result = replay(heldout, best["spread_bps"])

    fields = ["dataset", "spread_bps", "pnl", "fees",
              "fills", "final_inventory", "max_drawdown"]
    with (OUT / "historical_replay_results.csv").open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        for label, results in [
            ("calibration", cal_results),
            ("heldout", [held_result])
        ]:
            for result in results:
                w.writerow({"dataset": label, **result})

    print("BTCUSDT HISTORICAL REPLAY")
    print("Calibration rows:", len(calibration))
    print("Held-out rows:", len(heldout))
    print("\nCalibration spread comparison:")
    for x in cal_results:
        print(f'{x["spread_bps"]:>2} bps | PnL {x["pnl"]:>12.4f} | '
              f'fees {x["fees"]:>10.4f} | fills {x["fills"]}')
    print("\nSelected spread:", best["spread_bps"], "bps")
    print("Held-out PnL:", round(held_result["pnl"], 4))
    print("Held-out fees:", round(held_result["fees"], 4))
    print("Held-out fills:", held_result["fills"])
    print("Held-out max drawdown:", round(held_result["max_drawdown"], 4))
    print("Held-out final inventory:", round(held_result["final_inventory"], 6))
    print("\nSaved: results/historical_replay_results.csv")
    print("NOTE: OHLCV touch-based fill proxy; not actual queue/exchange fills.")

if __name__ == "__main__":
    main()

