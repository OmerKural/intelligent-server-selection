"""
Per-server RTT distribution (box plot of raw, per-ping RTT_MS — not the
running average). This is where jitter actually shows up: two servers can
converge to the same avg_rtt but have very different spread.

Usage:
    python analysis/plot_rtt_distribution.py [log_path] [-n TOP_N] [-o out.png]
"""

import argparse
import matplotlib.pyplot as plt

from log_parser import parse_log, short_host


def plot(df, top_n=15, out=None):
    rcv = df[df["event"] == "RCV"].copy()

    medians = rcv.groupby("host")["rtt_ms"].median().sort_values()
    top_hosts = medians.head(top_n).index

    data = [rcv[rcv["host"] == h]["rtt_ms"].values for h in top_hosts]
    labels = [short_host(h) for h in top_hosts]

    fig, ax = plt.subplots(figsize=(11, 7))
    ax.boxplot(data, vert=False, labels=labels, showfliers=True)
    ax.set_xlabel("RTT (ms)")
    ax.set_title(f"Per-ping RTT spread — {len(top_hosts)} lowest-median servers")
    ax.grid(axis="x", alpha=0.3)
    fig.tight_layout()

    if out:
        fig.savefig(out, dpi=150, bbox_inches="tight")
        print(f"Saved {out}")
    else:
        plt.show()


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("log", nargs="?", default="output/log.txt")
    p.add_argument("-n", "--top-n", type=int, default=15)
    p.add_argument("-o", "--out", default=None)
    args = p.parse_args()

    plot(parse_log(args.log), top_n=args.top_n, out=args.out)
