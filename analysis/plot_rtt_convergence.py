"""
RTT convergence per server: running-average RTT vs. ping round.

Usage:
    python analysis/plot_rtt_convergence.py [log_path] [-n TOP_N] [-o out.png]

Shows the top N servers by final avg_rtt_ms (i.e. the eventual winners),
so the plot stays readable even when the pool has hundreds of candidates.
A vertical line marks the end of the 3-round warmup phase (see
PingEngine::run(): "for (i = 0; i < 3; i++) ping(warmup)").
"""

import argparse
import matplotlib.pyplot as plt

from log_parser import parse_log, short_host

WARMUP_ROUNDS = 3


def plot(df, top_n=15, out=None):
    rcv = df[df["event"] == "RCV"].copy()

    # Rank servers by their RTT at the final observed sequence number.
    last_seq = rcv["seq"].max()
    final_rtt = (
        rcv[rcv["seq"] == last_seq]
        .set_index("host")["avg_rtt_ms"]
        .sort_values()
    )
    top_hosts = final_rtt.head(top_n).index

    fig, ax = plt.subplots(figsize=(12, 7))

    for host in top_hosts:
        sub = rcv[rcv["host"] == host].sort_values("seq")
        ax.plot(sub["seq"], sub["avg_rtt_ms"], marker=".", linewidth=1.3,
                label=short_host(host))

    if last_seq > WARMUP_ROUNDS:
        ax.axvline(WARMUP_ROUNDS + 0.5, color="grey", linestyle="--", linewidth=1)
        ax.text(WARMUP_ROUNDS + 0.6, ax.get_ylim()[1] * 0.97, "end of warmup",
                 fontsize=8, color="grey", va="top")

    ax.set_xlabel("Sequence number")
    ax.set_ylabel("Running average RTT (ms)")
    ax.set_title(f"RTT convergence — top {len(top_hosts)} servers by final RTT")
    ax.grid(alpha=0.3)
    ax.legend(bbox_to_anchor=(1.02, 1), loc="upper left", fontsize=8)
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
