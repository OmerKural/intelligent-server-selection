"""
Warmup estimate vs. final estimate: x = avg_rtt_ms after the 3-round warmup
(PingEngine::run() does "for i in 0..3: ping(warmup)" before ever pulling
candidates), y = avg_rtt_ms after all rounds. One point per server.

Points far off the y=x diagonal show how noisy a 3-sample average really is,
which is the actual evidence for (or against) cutting the pool to the
top-candidate_cnt after just 3 pings.

Usage:
    python analysis/plot_warmup_vs_final.py [log_path] [-o out.png]
"""

import argparse
import matplotlib.pyplot as plt

from log_parser import parse_log, short_host

WARMUP_ROUNDS = 3


def plot(df, out=None):
    rcv = df[df["event"] == "RCV"].copy()

    warmup = rcv[rcv["seq"] == WARMUP_ROUNDS].set_index("host")["avg_rtt_ms"]
    last_seq = rcv["seq"].max()
    final = rcv[rcv["seq"] == last_seq].set_index("host")["avg_rtt_ms"]

    joined = warmup.to_frame("warmup_rtt").join(final.to_frame("final_rtt"), how="inner")

    if joined.empty:
        raise ValueError(
            f"No servers have both SEQ={WARMUP_ROUNDS} and SEQ={last_seq} RCV rows — "
            "log may only cover the warmup phase, or candidate_cnt < pool size wasn't reached."
        )

    fig, ax = plt.subplots(figsize=(7, 7))
    ax.scatter(joined["warmup_rtt"], joined["final_rtt"], alpha=0.7, edgecolor="k", linewidth=0.3)

    lims = [
        min(joined["warmup_rtt"].min(), joined["final_rtt"].min()) * 0.95,
        max(joined["warmup_rtt"].max(), joined["final_rtt"].max()) * 1.05,
    ]
    ax.plot(lims, lims, "--", color="grey", linewidth=1, label="y = x (perfect agreement)")

    # Label the biggest outliers.
    joined["drift"] = (joined["final_rtt"] - joined["warmup_rtt"]).abs()
    for host, row in joined.sort_values("drift", ascending=False).head(5).iterrows():
        ax.annotate(short_host(host, 18), (row["warmup_rtt"], row["final_rtt"]),
                    fontsize=7, xytext=(4, 4), textcoords="offset points")

    ax.set_xlabel(f"avg RTT after {WARMUP_ROUNDS}-round warmup (ms)")
    ax.set_ylabel(f"avg RTT after all {last_seq} rounds (ms)")
    ax.set_title("Warmup estimate vs. converged estimate")
    ax.legend()
    ax.grid(alpha=0.3)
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
