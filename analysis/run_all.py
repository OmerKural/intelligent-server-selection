"""
Runs every plot in one go and saves PNGs to output/plots/.

Usage:
    python analysis/run_all.py [-l output/log.txt] [-r output/result.json] [-n TOP_N]
"""

import argparse
import os

from log_parser import parse_log
import plot_rtt_convergence
import plot_rtt_distribution
import plot_reliability_heatmap
import plot_event_timeline
import plot_round_success_rate
import plot_warmup_vs_final
import plot_score_scatter


def main():
    p = argparse.ArgumentParser()
    p.add_argument("-l", "--log", default="output/log.txt")
    p.add_argument("-r", "--result", default="output/result.json")
    p.add_argument("-n", "--top-n", type=int, default=15)
    p.add_argument("-d", "--out-dir", default="output/plots")
    args = p.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    df = parse_log(args.log)

    plot_rtt_convergence.plot(df, top_n=args.top_n,
                               out=f"{args.out_dir}/rtt_convergence.png")
    plot_rtt_distribution.plot(df, top_n=args.top_n,
                                out=f"{args.out_dir}/rtt_distribution.png")
    plot_reliability_heatmap.plot(df, top_n=max(args.top_n, 40),
                                   out=f"{args.out_dir}/reliability_heatmap.png")
    plot_event_timeline.plot(df, top_n=args.top_n,
                              out=f"{args.out_dir}/event_timeline.png")
    plot_round_success_rate.plot(df, out=f"{args.out_dir}/round_success_rate.png")

    try:
        plot_warmup_vs_final.plot(df, out=f"{args.out_dir}/warmup_vs_final.png")
    except ValueError as e:
        print(f"Skipping warmup_vs_final: {e}")

    if os.path.exists(args.result):
        import json
        with open(args.result) as f:
            records = json.load(f)
        plot_score_scatter.plot(records, out=f"{args.out_dir}/score_scatter.png")
    else:
        print(f"Skipping score_scatter: {args.result} not found")

    print(f"\nAll plots written to {args.out_dir}/")


if __name__ == "__main__":
    main()
