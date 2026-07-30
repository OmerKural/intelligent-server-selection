"""
Validate this project's measured loss % and RTT against Linux's system
`ping`, run one host at a time.

IMPORTANT CAVEAT: PingEngine tests many servers concurrently over a single
shared raw socket (see PingEngine::ping() / try_send() / try_receive()).
System `ping` here tests each host in isolation, one at a time, with no
socket contention from other in-flight sessions. These are NOT the same
measurement conditions:
  - Concurrent testing can see extra loss/RTT from local send/recv buffer
    pressure (the SO_RCVBUF/SO_SNDBUF issue you were already debugging).
  - Serial `ping` can't reveal that kind of contention at all.
So expect the concurrent run's loss/RTT to be equal-or-worse than serial
ping, not identical. A small, random-looking gap is just noise. A large,
consistent gap (e.g. your tool reports 20% loss but serial ping reports 0%
on the same hosts) points at the concurrent implementation, not the network.

Usage:
    python3 analysis/validate_with_system_ping.py output/result.json \
        -c 10 -i 0.5 -W 1 -o output/ping_validation.csv

    # quick spot-check on just the top 10 ranked servers
    python3 analysis/validate_with_system_ping.py output/result.json -n 10

    # run 30 pings concurrently instead of the default 20
    python3 analysis/validate_with_system_ping.py output/result.json -w 30

NOTE ON CONCURRENCY: `ping` spends nearly all its time blocked waiting on
the network, so this uses a thread pool (subprocess.run releases the GIL
while waiting) rather than multiprocessing. Running many pings concurrently
also puts you back closer to your engine's actual measurement conditions
(shared local resource contention) instead of the fully-serial, one-host-
at-a-time baseline -- worth keeping in mind when comparing loss numbers.
Very high --workers values (>50-100) may hit per-process fd/socket limits
or local rate limiting depending on your system; if runs start erroring,
dial it back.
"""

import argparse
import json
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed
import os
import matplotlib.pyplot as plt
    
import pandas as pd

LOSS_RE = re.compile(r"(\d+(?:\.\d+)?)% packet loss")
# captures avg and mdev out of "rtt min/avg/max/mdev = a/b/c/d ms"
# mdev is ping's own jitter estimate (mean deviation of RTT samples).
RTT_RE = re.compile(r"= [\d.]+/([\d.]+)/[\d.]+/([\d.]+)")


def run_ping(host, count, interval, timeout_s, use_sudo=False):
    cmd = (["sudo"] if use_sudo else []) + [
        "ping", "-c", str(count), "-i", str(interval), "-W", str(timeout_s), host
    ]
    wall_timeout = count * max(interval, 1.0) + timeout_s + 5
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True, timeout=wall_timeout)
    except subprocess.TimeoutExpired:
        return None, None, None, "process timed out"
    except FileNotFoundError:
        return None, None, None, "ping binary not found"

    out = proc.stdout
    loss_m = LOSS_RE.search(out)
    rtt_m = RTT_RE.search(out)
    loss = float(loss_m.group(1)) if loss_m else None
    rtt = float(rtt_m.group(1)) if rtt_m else None
    jitter = float(rtt_m.group(2)) if rtt_m else None
    err = None if loss_m else (proc.stderr.strip() or "could not parse ping output")
    return loss, rtt, jitter, err


def main():
    p = argparse.ArgumentParser()
    p.add_argument("result_json", help="output/result.json or a server_history.json")
    p.add_argument("-c", "--count", type=int, default=10,
                    help="packet count, matches PING_COUNT in ping_session.h")
    p.add_argument("-i", "--interval", type=float, default=0.5,
                    help="seconds between pings; <0.2 needs root on Linux")
    p.add_argument("-W", "--timeout", type=float, default=1,
                    help="per-packet reply timeout in seconds (some ping "
                         "builds only accept integers here — check `ping -V`)")
    p.add_argument("--sudo", action="store_true",
                    help="prefix ping with sudo (rarely needed; system ping "
                         "uses SOCK_DGRAM ICMP, not raw sockets)")
    p.add_argument("-n", "--limit", type=int, default=None,
                    help="only test the first N hosts (result.json is already "
                         "rank-sorted, so this tests the top N candidates)")
    p.add_argument("-w", "--workers", type=int, default=20,
                    help="number of ping processes to run concurrently")
    p.add_argument("-o", "--out", default="output/ping_validation.csv")
    args = p.parse_args()

    with open(args.result_json) as f:
        records = json.load(f)
    if args.limit:
        records = records[: args.limit]

    total = len(records)
    results = [None] * total  # preserve original rank order regardless of completion order
    done = 0

    with ThreadPoolExecutor(max_workers=args.workers) as pool:
        future_to_idx = {
            pool.submit(run_ping, rec["host"], args.count, args.interval,
                        args.timeout, args.sudo): idx
            for idx, rec in enumerate(records)
        }
        for future in as_completed(future_to_idx):
            idx = future_to_idx[future]
            host = records[idx]["host"]
            loss, rtt, jitter, err = future.result()
            done += 1
            status = f"warning: {err}" if err else f"loss={loss}% rtt={rtt}ms jitter={jitter}ms"
            print(f"[{done}/{total}] {host}: {status}", file=sys.stderr)
            results[idx] = (loss, rtt, jitter)

    rows = []
    for rec, (loss, rtt, jitter) in zip(records, results):
        rows.append({
            "host": rec["host"],
            "tool_loss_pct": rec.get("loss_pct"),
            "system_ping_loss_pct": loss,
            "tool_avg_rtt_ms": rec.get("avg_rtt_ms"),
            "system_ping_avg_rtt_ms": rtt,
            "tool_jitter_ms": rec.get("jitter_ms"),
            "system_ping_jitter_ms": jitter,
        })

    df = pd.DataFrame(rows)

    df["loss_diff_pp"] = df["system_ping_loss_pct"] - df["tool_loss_pct"]
    df["rtt_diff_ms"] = df["system_ping_avg_rtt_ms"] - df["tool_avg_rtt_ms"]

    df.to_csv(args.out, index=False)

    # -------------------------------
    # Generate plots
    # -------------------------------
    os.makedirs("output", exist_ok=True)

    # Loss comparison
    plt.figure(figsize=(12, 5))
    plt.plot(df.index, df["tool_loss_pct"], "o-", label="Tool")
    plt.plot(df.index, df["system_ping_loss_pct"], "s-", label="System ping")
    plt.xlabel("Rank")
    plt.ylabel("Loss (%)")
    plt.title("Packet loss comparison")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    plt.savefig("output/loss_comparison.png")
    plt.close()

    # RTT comparison
    plt.figure(figsize=(12, 5))
    plt.plot(df.index, df["tool_avg_rtt_ms"], "o-", label="Tool")
    plt.plot(df.index, df["system_ping_avg_rtt_ms"], "s-", label="System ping")
    plt.xlabel("Rank")
    plt.ylabel("Average RTT (ms)")
    plt.title("Average RTT comparison")
    plt.grid(True)
    plt.legend()
    plt.tight_layout()
    plt.savefig("output/rtt_comparison.png")
    plt.close()

    # RTT difference vs jitter
    plt.figure(figsize=(7, 6))
    plt.scatter(
        df["system_ping_jitter_ms"],
        df["rtt_diff_ms"].abs()
    )
    plt.xlabel("System ping jitter (mdev) [ms]")
    plt.ylabel("|RTT difference| [ms]")
    plt.title("RTT difference vs jitter")
    plt.grid(True)
    plt.tight_layout()
    plt.savefig("output/rtt_diff_vs_jitter.png")
    plt.close()

    # Loss difference vs jitter
    plt.figure(figsize=(7, 6))
    plt.scatter(
        df["system_ping_jitter_ms"],
        df["loss_diff_pp"].abs()
    )
    plt.xlabel("System ping jitter (mdev) [ms]")
    plt.ylabel("|Loss difference| [percentage points]")
    plt.title("Loss difference vs jitter")
    plt.grid(True)
    plt.tight_layout()
    plt.savefig("output/loss_diff_vs_jitter.png")
    plt.close()

    # -------------------------------
    # Existing summary
    # -------------------------------
    with pd.option_context("display.max_rows", None, "display.width", 140):
        print(df.to_string(index=False))

    n = len(df)
    mismatches = df[df["loss_diff_pp"].abs() > 5]

    print(f"\n{n} hosts tested, {len(mismatches)} with >5pp loss discrepancy.")
    print(f"Saved {args.out}")
    print("Plots saved in output/")

if __name__ == "__main__":
    main()