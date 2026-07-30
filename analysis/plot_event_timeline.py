"""
Event timeline: every SND/RCV/TIMEOUT plotted as a point in (wall-clock time,
host) space. This is the plot that actually shows off the concurrent,
poll()-based engine — you can see a whole round's worth of sends fire
essentially simultaneously, then replies trickle back over the following
milliseconds in RTT order, rather than the strictly sequential
send-wait-receive pattern a naive blocking pinger would produce.

Usage:
    python analysis/plot_event_timeline.py [log_path] [-n TOP_N] [-o out.png]
"""

import argparse
import matplotlib.pyplot as plt

from log_parser import parse_log, short_host

STYLE = {
    "SND": dict(marker="|", color="#1f77b4", s=60, label="Send"),
    "RCV": dict(marker="o", color="#2ca02c", s=18, label="Receive"),
    "TIMEOUT": dict(marker="x", color="#d62728", s=40, label="Timeout"),
}


def plot(df, top_n=25, out=None):
    # Keep the plot readable: show the first N hosts encountered.
    hosts = df["host"].drop_duplicates().head(top_n).tolist()
    sub = df[df["host"].isin(hosts)].copy()

    y_pos = {h: i for i, h in enumerate(hosts)}
    sub["y"] = sub["host"].map(y_pos)

    fig, ax = plt.subplots(figsize=(13, max(4, len(hosts) * 0.3)))

    for event, style in STYLE.items():
        e = sub[sub["event"] == event]
        ax.scatter(e["t_rel_s"], e["y"], **style)

    ax.set_yticks(range(len(hosts)))
    ax.set_yticklabels([short_host(h) for h in hosts], fontsize=7)
    ax.set_xlabel("Time since first send (s)")
    ax.set_title("Ping event timeline (concurrency check)")
    ax.legend(loc="upper right")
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
    p.add_argument("-n", "--top-n", type=int, default=25)
    p.add_argument("-o", "--out", default=None)
    args = p.parse_args()

    plot(parse_log(args.log), top_n=args.top_n, out=args.out)
