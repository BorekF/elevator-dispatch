"""Draw charts from results/compare.csv.

Writes two pictures, each telling one story:
  results/capacity.png  how much traffic the elevators can handle with each algorithm
  results/waiting.png   how long people wait in normal traffic (below every algorithm's limit)

A "simulated day" is one seed: one random list of people, the same for every algorithm.
"""

from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # write files, no window
import matplotlib.pyplot as plt
import pandas as pd
from matplotlib.patches import Patch

CSV_PATH = Path("results/compare.csv")
OUT_DIR = Path("results")

# Only for chart labels; must match BuildingParams and simulationLength in compare.cpp
SETUP = "2 elevators, 10 floors"
DAY_HOURS = 3

# Waiting chart only goes up to this load: here every algorithm still keeps up,
# so waiting times compare the algorithms and not the length of the simulation
NORMAL_TRAFFIC_MAX_LOAD = 12

# An algorithm "keeps up" at a load if it delivers at least this share of arriving people
KEEPS_UP_SHARE = 0.95


def per_load(ok: pd.DataFrame, brain: str, column: str) -> pd.DataFrame:
    """For one algorithm: mean, best and worst day, and number of finished days, per load."""
    groups = ok[ok["brain"] == brain].groupby("peoplePerMinute")[column]
    return pd.DataFrame({"mean": groups.mean(), "low": groups.min(), "high": groups.max(),
                         "days": groups.size()})


def draw_capacity(runs: pd.DataFrame, ok: pd.DataFrame, brains: list[str], days: int) -> None:
    fig, ax = plt.subplots(figsize=(8, 7))
    loads = sorted(runs["peoplePerMinute"].unique())
    ax.plot(loads, loads, linestyle="--", color="gray", label="keeping up with everyone")

    for brain in brains:
        stats = per_load(ok, brain, "delivered")
        complete = stats["days"] == days
        line = ax.plot(stats.index[complete], stats["mean"][complete], marker="o",
                       markersize=5, linewidth=2, label=brain)
        color = line[0].get_color()

        # Loads where some days did not finish: hollow points, dashed line, how many failed.
        # Their mean comes only from the luckier days, so it is better than reality
        partial = stats[~complete]
        if not partial.empty:
            dashed = pd.concat([stats["mean"][complete].tail(1), partial["mean"]])
            ax.plot(dashed.index, dashed.values, linestyle="--", color=color, alpha=0.6)
            ax.plot(partial.index, partial["mean"], marker="o", markersize=7, linestyle="",
                    markerfacecolor="white", color=color)
            for load, row in partial.iterrows():
                ax.annotate(f"{days - int(row['days'])} of {days} days\ndidn't finish",
                            (load, row["mean"]), textcoords="offset points", xytext=(0, -28),
                            ha="center", fontsize=8, color=color)

        # Highest load at which the algorithm still delivers (almost) everyone
        keeps_up = stats[complete & (stats["mean"] >= KEEPS_UP_SHARE * stats.index)]
        if not keeps_up.empty:
            limit = keeps_up.index.max()
            ax.annotate(f"{brain}: keeps up to ~{limit:g}/min", (limit, keeps_up["mean"][limit]),
                        textcoords="offset points", xytext=(-15, 45), ha="right",
                        fontsize=10, color=color, fontweight="bold",
                        arrowprops={"arrowstyle": "->", "color": color})

    ax.set_xlabel("People arriving per minute")
    ax.set_ylabel("People delivered per minute")
    ax.set_title(f"How much traffic can {SETUP} handle?\n"
                 "Below the gray line the elevators can't keep up and queues grow without end",
                 fontsize=11)
    ax.set_xlim(0, max(loads) + 3)
    ax.set_ylim(0, max(loads) + 3)
    ax.set_aspect("equal")
    ax.grid(alpha=0.3)
    ax.legend(loc="lower right")
    fig.text(0.5, 0.01, f"Each point: average of {days} simulated days, {DAY_HOURS} h each",
             ha="center", fontsize=8, color="gray")
    fig.tight_layout(rect=(0, 0.03, 1, 1))
    fig.savefig(OUT_DIR / "capacity.png", dpi=120)
    print(f"Written {OUT_DIR / 'capacity.png'}")


def draw_waiting(ok: pd.DataFrame, brains: list[str], days: int) -> None:
    normal = ok[ok["peoplePerMinute"] <= NORMAL_TRAFFIC_MAX_LOAD]
    fig, axes = plt.subplots(1, 2, figsize=(13, 5.5))
    panels = [
        ("waitMean", "Average wait for an elevator"),
        ("waitP95", "95% of people wait less than this"),
    ]
    for ax, (column, title) in zip(axes, panels):
        for brain in brains:
            stats = per_load(normal, brain, column)
            line = ax.plot(stats.index, stats["mean"], marker="o", markersize=5, linewidth=2,
                           label=brain)
            color = line[0].get_color()
            ax.fill_between(stats.index, stats["low"], stats["high"], alpha=0.2, color=color)
            last = stats.index.max()
            ax.annotate(f"{stats['mean'][last]:.0f} s", (last, stats["mean"][last]),
                        textcoords="offset points", xytext=(8, -4), fontsize=10, color=color,
                        fontweight="bold")
        ax.set_title(title)
        ax.set_xlabel("People arriving per minute")
        ax.set_ylabel("Seconds")
        ax.set_xlim(0, NORMAL_TRAFFIC_MAX_LOAD + 1.5)
        ax.set_ylim(bottom=0)
        ax.grid(alpha=0.3)

    handles, labels = axes[0].get_legend_handles_labels()
    handles.append(Patch(color="gray", alpha=0.3))
    labels.append(f"shaded: best to worst of {days} days")
    axes[0].legend(handles, labels, loc="upper left")

    fig.suptitle(f"Waiting time in normal traffic ({SETUP})", fontsize=13)
    fig.text(0.5, 0.01,
             f"Each point: average of {days} simulated days, {DAY_HOURS} h each. "
             f"Only loads up to {NORMAL_TRAFFIC_MAX_LOAD}/min, where every algorithm keeps up "
             "(see capacity chart).",
             ha="center", fontsize=8, color="gray")
    fig.tight_layout(rect=(0, 0.03, 1, 1))
    fig.savefig(OUT_DIR / "waiting.png", dpi=120)
    print(f"Written {OUT_DIR / 'waiting.png'}")


def main() -> None:
    runs = pd.read_csv(CSV_PATH)
    runs["delivered"] = runs["requests"] / runs["lastExit"] * 60  # people per minute
    ok = runs[runs["status"] == "OK"]
    brains = list(runs["brain"].unique())  # keep the order from the CSV
    days = runs["seed"].nunique()

    OUT_DIR.mkdir(exist_ok=True)
    draw_capacity(runs, ok, brains, days)
    draw_waiting(ok, brains, days)

    failed = (runs.assign(failed=runs["status"] != "OK")
                  .pivot_table(index="peoplePerMinute", columns="brain", values="failed",
                               aggfunc="sum")[brains])
    print(f"\nDays that did not finish, out of {days}:")
    print(failed[failed.sum(axis=1) > 0].to_string())


if __name__ == "__main__":
    main()
