"""
Parses output/log.txt produced by PingSession's SND/RCV/TIMEOUT logging
into a tidy pandas DataFrame that every plotting script builds on.

Expected log line formats (after the RTT/TIME logging fix):
  SND INFO:     Host=<host>, SEQ=<int>, TIME=<epoch_ms>
  RCV INFO:     Host=<host>, SEQ=<int>, RTT_MS=<float>, AVG_RTT_MS=<float>, TIME=<epoch_ms>
  TIMEOUT INFO: Host=<host>, SEQ=<int>, TIME=<epoch_ms>
"""

import re
import pandas as pd

_SND = re.compile(r"^SND INFO: Host=(?P<host>.*?), SEQ=(?P<seq>\d+), TIME=(?P<time>\d+)")
_RCV = re.compile(
    r"^RCV INFO: Host=(?P<host>.*?), SEQ=(?P<seq>\d+), "
    r"RTT_MS=(?P<rtt>[\d.]+), AVG_RTT_MS=(?P<avg_rtt>[\d.]+), TIME=(?P<time>\d+)"
)
_TIMEOUT = re.compile(r"^TIMEOUT INFO: Host=(?P<host>.*?), SEQ=(?P<seq>\d+), TIME=(?P<time>\d+)")


def parse_log(path: str = "output/log.txt") -> pd.DataFrame:
    """Returns a DataFrame with one row per SND/RCV/TIMEOUT event.

    Columns: event (SND/RCV/TIMEOUT), host, seq, time_ms, rtt_ms, avg_rtt_ms
    rtt_ms / avg_rtt_ms are NaN for SND and TIMEOUT rows.
    time_ms is wall-clock epoch milliseconds (from timestamp_ms()).
    """
    rows = []

    with open(path) as f:
        for line in f:
            if m := _RCV.match(line):
                rows.append({
                    "event": "RCV",
                    "host": m["host"],
                    "seq": int(m["seq"]),
                    "time_ms": int(m["time"]),
                    "rtt_ms": float(m["rtt"]),
                    "avg_rtt_ms": float(m["avg_rtt"]),
                })
            elif m := _SND.match(line):
                rows.append({
                    "event": "SND",
                    "host": m["host"],
                    "seq": int(m["seq"]),
                    "time_ms": int(m["time"]),
                    "rtt_ms": float("nan"),
                    "avg_rtt_ms": float("nan"),
                })
            elif m := _TIMEOUT.match(line):
                rows.append({
                    "event": "TIMEOUT",
                    "host": m["host"],
                    "seq": int(m["seq"]),
                    "time_ms": int(m["time"]),
                    "rtt_ms": float("nan"),
                    "avg_rtt_ms": float("nan"),
                })

    if not rows:
        raise ValueError(
            f"No SND/RCV/TIMEOUT lines matched in {path}. "
            "Check that the log was produced after the RTT/TIME logging fix."
        )

    df = pd.DataFrame(rows)
    df["t0_ms"] = df["time_ms"].min()
    df["t_rel_s"] = (df["time_ms"] - df["t0_ms"]) / 1000.0
    return df.sort_values(["time_ms"]).reset_index(drop=True)


def short_host(host: str, maxlen: int = 28) -> str:
    """Truncate a hostname for legend/axis labels."""
    return host if len(host) <= maxlen else host[: maxlen - 1] + "\u2026"


if __name__ == "__main__":
    import sys
    path = sys.argv[1] if len(sys.argv) > 1 else "output/log.txt"
    df = parse_log(path)
    print(df["event"].value_counts())
    print(df.head())
