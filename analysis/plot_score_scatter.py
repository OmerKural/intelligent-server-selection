"""
Final ranking score decomposition: scatter of avg_rtt_ms (x) vs jitter_ms (y)
for every ranked server, colored by score. score = 0.6*avg_rtt + 0.4*jitter
(see Server::calculate_score in src/server.cpp), so this shows at a glance
whether RTT or jitter is actually driving a given server's rank, and flags
servers with great RTT but bad jitter (or vice versa) that the fixed 0.6/0.4
weighting might be over- or under-valuing. Loss isn't in the score yet
(still a commented-out TODO), so it's shown as marker size here instead —
useful for spotting servers whose good score is hiding real packet loss.

Usage:
    python analysis/plot_score_scatter.py [result_json_path] [-o out.png]
"""

import argparse
import json
import matplotlib.pyplot as plt

from log_parser import short_host


def plot(records, out=None):
    rtt = [r["avg_rtt_ms"] for r in records]
    jitter = [r["jitter_ms"] for r in records]
    score = [r["score"] for r in records]
    loss = [r.get("loss_percentage", 0.0) for r in records]
    hosts = [r["host"] for r in records]

    fig, ax = plt.subplots(figsize=(9, 7))
    sizes = [30 + l * 40 for l in loss]  # bigger marker = more loss
    sc = ax.scatter(rtt, jitter, c=score, s=sizes, cmap="viridis_r",
                     edgecolor="k", linewidth=0.4, alpha=0.85)

    for r, j, h, s in sorted(zip(rtt, jitter, hosts, score), key=lambda t: t[3])[:5]:
        ax.annotate(short_host(h, 20), (r, j), fontsize=7,
                    xytext=(4, 4), textcoords="offset points")

    cbar = fig.colorbar(sc)
    cbar.set_label("score (lower = better)")

    ax.set_xlabel("avg RTT (ms)")
    ax.set_ylabel("jitter (ms)")
    ax.set_title("Ranked servers: RTT vs. jitter (marker size ~ packet loss)")
    ax.grid(alpha=0.3)
    fig.tight_layout()

    if out:
        fig.savefig(out, dpi=150, bbox_inches="tight")
        print(f"Saved {out}")
    else:
        plt.show()


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("result", nargs="?", default="output/result.json")
    p.add_argument("-o", "--out", default=None)
    args = p.parse_args()

    with open(args.result) as f:
        records = json.load(f)

    plot(records, out=args.out)
