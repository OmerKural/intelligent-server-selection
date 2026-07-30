"""
Per-round success rate: fraction of pings that got a reply vs. timed out,
for each sequence number. This replaces the old survival.py, which counted
"active servers" per seq — under the current heap-based candidate loop that
number barely moves (the pool size is fixed each round by candidate_cnt),
so the more informative signal is *how reliable* each round was, not how
many servers were in it.

Usage:
    python analysis/plot_round_success_rate.py [log_path] [-o out.png]
"""

import argparse
import matplotlib.pyplot as plt

from log_parser import parse_log


def plot(df, out=None):
    outcomes = df[df["event"].isin(["RCV", "TIMEOUT"])].copy()
    grouped = outcomes.groupby(["seq", "event"]).size().unstack(fill_value=0)

    for col in ("RCV", "TIMEOUT"):
        if col not in grouped:
            grouped[col] = 0

    grouped["total"] = grouped["RCV"] + grouped["TIMEOUT"]
    grouped["success_rate"] = grouped["RCV"] / grouped["total"]

    fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(10, 7), sharex=True)

    ax1.bar(grouped.index - 0.15, grouped["RCV"], width=0.3, label="Received", color="#2ca02c")
    ax1.bar(grouped.index + 0.15, grouped["TIMEOUT"], width=0.3, label="Timeout", color="#d62728")
    ax1.set_ylabel("Count")
    ax1.set_title("Ping outcomes per round")
    ax1.legend()
    ax1.grid(axis="y", alpha=0.3)

    ax2.plot(grouped.index, grouped["success_rate"] * 100, marker="o", color="#1f77b4")
    ax2.set_ylim(0, 105)
    ax2.set_ylabel("Success rate (%)")
    ax2.set_xlabel("Sequence number")
    ax2.grid(alpha=0.3)

    fig.tight_layout()

    if out:
        fig.savefig(out, dpi=150, bbox_inches="tight")
        print(f"Saved {out}")
    else:
        plt.show()


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("log", nargs="?", default="output/log.txt")
    p.add_argument("-o", "--out", default=None)
    args = p.parse_args()

    plot(parse_log(args.log), out=args.out)
