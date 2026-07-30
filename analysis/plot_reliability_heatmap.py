"""
Reliability heatmap: one row per server, one column per sequence number,
colored by whether that ping was received or timed out.

Doesn't need the RTT fix at all (works off SND/RCV/TIMEOUT alone) — useful
even on old-format logs. Good for spotting whether loss is random per-server
or concentrated at specific sequence numbers (e.g. socket buffer pressure
during the ~1625-way warmup fan-out).

Usage:
    python analysis/plot_reliability_heatmap.py [log_path] [-n TOP_N] [-o out.png]
"""

import argparse
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap

from log_parser import parse_log, short_host


def plot(df, top_n=60, out=None):
    outcomes = df[df["event"].isin(["RCV", "TIMEOUT"])].copy()

    loss_rate = (
        outcomes.assign(is_timeout=outcomes["event"].eq("TIMEOUT"))
        .groupby("host")["is_timeout"].mean()
        .sort_values(ascending=False)
    )
    hosts = loss_rate.head(top_n).index.tolist()
    seqs = sorted(outcomes["seq"].unique())

    # matrix: 0 = no data, 1 = received, 2 = timeout
    mat = np.zeros((len(hosts), len(seqs)))
    host_idx = {h: i for i, h in enumerate(hosts)}
    seq_idx = {s: i for i, s in enumerate(seqs)}

    for _, row in outcomes[outcomes["host"].isin(hosts)].iterrows():
        mat[host_idx[row["host"]], seq_idx[row["seq"]]] = 1 if row["event"] == "RCV" else 2

    cmap = ListedColormap(["#eeeeee", "#2ca02c", "#d62728"])  # grey / green / red

    fig, ax = plt.subplots(figsize=(max(8, len(seqs) * 0.5), max(4, len(hosts) * 0.28)))
    ax.imshow(mat, aspect="auto", cmap=cmap, vmin=0, vmax=2)

    ax.set_xticks(range(len(seqs)))
    ax.set_xticklabels(seqs)
    ax.set_yticks(range(len(hosts)))
    ax.set_yticklabels([short_host(h) for h in hosts], fontsize=7)
    ax.set_xlabel("Sequence number")
    ax.set_title("Ping outcome per server/round (green=received, red=timeout)")
    fig.tight_layout()

    if out:
        fig.savefig(out, dpi=150, bbox_inches="tight")
        print(f"Saved {out}")
    else:
        plt.show()


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("log", nargs="?", default="output/log.txt")
    p.add_argument("-n", "--top-n", type=int, default=60,
                    help="max rows to show, ranked by highest timeout rate first")
    p.add_argument("-o", "--out", default=None)
    args = p.parse_args()

    plot(parse_log(args.log), top_n=args.top_n, out=args.out)
