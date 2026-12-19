import matplotlib.pyplot as plt
import pandas as pd

# -----------------------------------------------------------------------------
# 1. DATA PREPARATION (EXACT VALUES PROVIDED)
# -----------------------------------------------------------------------------
data = {
    "Strategy": [
        "Fixed Spread",
        "Volatility Adjusted",
        "Inventory Aware",
        "Inventory + Volatility",
        "Order Flow Aware",
    ],
    "Mean PnL": [4048.76, 6734.42, 3692.03, 5937.59, 4058.53],
}

df = pd.DataFrame(data)

# Sort strategies from highest Mean P&L to lowest (ascending for horizontal bar chart display)
df = df.sort_values(by="Mean PnL", ascending=True).reset_index(drop=True)

# -----------------------------------------------------------------------------
# 2. FIGURE SETUP & CANVAS DIMENSIONS (16:9 LANDSCAPE RATIO)
# -----------------------------------------------------------------------------
# 16:9 landscape aspect ratio (12 x 6.75 inches at 300 DPI yields exact 3600 x 2025 high-res print/export)
fig, ax = plt.subplots(figsize=(12, 6.75), dpi=300)
fig.patch.set_facecolor("#FFFFFF")
ax.set_facecolor("#FFFFFF")

# -----------------------------------------------------------------------------
# 3. BAR CHART RENDERING & STYLING
# -----------------------------------------------------------------------------
bars = ax.barh(
    df["Strategy"],
    df["Mean PnL"],
    color="#1F4E79",  # Academic/Institutional Deep Navy
    height=0.55,
    edgecolor="#1A2530",
    linewidth=0.8,
    zorder=3,
)

# Subtle vertical gridlines for quantitative clarity
ax.grid(
    visible=True,
    which="major",
    axis="x",
    color="#E0E0E0",
    linestyle="--",
    linewidth=0.7,
    zorder=0,
)
ax.set_axisbelow(True)

# Minimalist Spines (Academic style: left & bottom visible, top & right removed)
ax.spines["top"].set_visible(False)
ax.spines["right"].set_visible(False)
ax.spines["left"].set_color("#2C3E50")
ax.spines["left"].set_linewidth(1.0)
ax.spines["bottom"].set_color("#2C3E50")
ax.spines["bottom"].set_linewidth(1.0)

# -----------------------------------------------------------------------------
# 4. DATA LABELS & AXIS FORMATTING
# -----------------------------------------------------------------------------
# Add exact dollar value at the end of each bar with generous spacing
max_val = df["Mean PnL"].max()
x_offset = max_val * 0.015  # Dynamic padding relative to max scale

for bar in bars:
    width = bar.get_width()
    y_pos = bar.get_y() + bar.get_height() / 2.0

    ax.annotate(
        f"${width:,.2f}",
        xy=(width + x_offset, y_pos),
        xytext=(0, 0),
        textcoords="offset points",
        ha="left",
        va="center",
        fontsize=11,
        fontweight="bold",
        color="#1A2530",
    )

# Axis titles and tick formatting
ax.set_xlabel(
    "Mean P&L ($)", fontsize=12, fontweight="bold", color="#1A2530", labelpad=12
)
ax.set_ylabel(
    "Strategy", fontsize=12, fontweight="bold", color="#1A2530", labelpad=12
)

ax.tick_params(axis="x", labelsize=10.5, colors="#2C3E50")
ax.tick_params(axis="y", labelsize=11, colors="#2C3E50")

# Extend X-axis limit to prevent data labels from touching or clipping off the right edge
ax.set_xlim(0, max_val * 1.15)
ax.xaxis.set_major_formatter("${x:,.0f}")

# -----------------------------------------------------------------------------
# 5. TITLE & FOOTNOTE (WITH PLENTY OF MARGIN)
# -----------------------------------------------------------------------------
plt.title(
    "Mean P&L by Market-Making Strategy",
    fontsize=16,
    fontweight="bold",
    color="#1A2530",
    pad=25,
    loc="left",
)

# Footer note cleanly inside the canvas
fig.text(
    0.08,
    0.02,
    "Synthetic Monte Carlo simulation — 50 trials × 1,000 steps per trial",
    fontsize=9.5,
    fontstyle="italic",
    color="#555555",
    ha="left",
)

# -----------------------------------------------------------------------------
# 6. EXPORTING
# -----------------------------------------------------------------------------
plt.subplots_adjust(left=0.22, right=0.92, top=0.88, bottom=0.14)
plt.savefig("mean_pnl_by_strategy.png", dpi=300, bbox_inches="tight")
plt.show()