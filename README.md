# intelligent-server-selection

A C++20 network measurement tool that concurrently probes a large pool of SpeedTest servers over **raw ICMP sockets**, scores them by RTT / jitter / packet loss, and ranks the best candidates — instead of trusting a provider's default server picker.

## Features

- **Concurrent ICMP probing** — pings 1,600+ servers in parallel over a single non-blocking raw socket using `poll()`, rather than one blocking ping at a time.
- **Min-heap candidate scheduler** — runs a 3-round warmup across the full pool, then keeps only the top-N candidates alive (re-evaluated continuously) so measurement time doesn't scale with pool size.
- **Weighted scoring** — ranks servers by a combination of average RTT, jitter (EWMA), and a packet-loss penalty.
- **TTL-based DNS caching** — resolved hostnames are cached per-country with an expiry, avoiding repeated `getaddrinfo()` calls on every run.
- **Persistent history** — results are merged into a running per-server average across multiple test sessions, so rankings improve over time.
- **Analysis suite** — a companion Python (pandas/matplotlib) toolkit that parses run logs to plot RTT convergence, jitter distribution, round success rate, and validates results against system `ping`.

## Tech Stack

| Category | Technologies |
|---|---|
| Core engine | C++20, raw ICMP sockets, `poll()` non-blocking I/O |
| Build | CMake (FetchContent), GCC |
| Dependencies | [nlohmann/json](https://github.com/nlohmann/json) |
| Deployment | Docker |
| Analysis | Python, pandas, matplotlib |
| Data | 15,000+ SpeedTest servers across 200+ countries |

## How It Works

1. **Load** — server list for a country is loaded and hostnames resolved (with DNS caching).
2. **Warmup** — every server gets 3 quick pings to produce an initial score.
3. **Candidate selection** — a min-heap picks the top-N servers by score.
4. **Refinement loop** — candidates keep getting pinged; as scores update, weaker candidates are swapped out for better-scoring servers still in the heap.
5. **Ranking** — final scores are merged with historical data and printed / exported.

## Build & Run

### Native (Linux)

```bash
git clone <repo-url>
cd intelligent-server-selection
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Raw sockets need elevated privileges:
sudo ./build/intelligent-server-selection -t -c TR
```

### Docker

```bash
docker build -t server-selection .
docker run --cap-add=NET_RAW --rm server-selection -t -c TR
```

## Usage

```
Usage: intelligent-server-selection [OPTIONS]

  -t              Test (ping) every server in the selected country.
  -r              Rank servers using existing history data.
  -c <CC>         Two-letter ISO country code (default: TR).
  -n <count>      Ping packets sent per server (default: 10).
  -x <count>      Number of candidate servers to keep (default: 50).
  -o [filename]   Save the ranking as JSON to output/<filename>.
  -h              Show help.

Examples:
  intelligent-server-selection -t -c DE
  intelligent-server-selection -t -r -c US -o result.json
```

## Analysis & Visualization

```bash
pip install pandas matplotlib
python analysis/run_all.py
```

Generates plots under `output/plots/`:

| Plot | Shows |
|---|---|
| `rtt_convergence.png` | How each server's running-average RTT stabilizes over rounds |
| `event_timeline.png` | Send/receive/timeout events over time — visual proof of concurrency |
| `score_scatter.png` | RTT vs. jitter, colored by final score |
| `round_success_rate.png` | Reply rate per ping round |

## Project Structure

```
├── src/, includes/     # core engine (PingEngine, PingSession, ICMPSocket, DNSResolver, ...)
├── utils/              # JSON I/O, timestamps helpers
├── analysis/           # Python plotting & validation scripts
├── data/               # server lists, DNS cache, historical records (by country)
├── output/             # logs, rankings, generated plots
└── Dockerfile, CMakeLists.txt
```