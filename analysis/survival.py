import re
from collections import defaultdict
import matplotlib.pyplot as plt

servers = defaultdict(set)

with open("output/log.txt") as f:
    for line in f:
        match = re.search(
            r"Host=(.*?), SEQ=(\d+), AVG_RTT=([\d.]+)",
            line
        )

        if match:
            host, seq, _ = match.groups()
            servers[int(seq)].add(host)


seqs = sorted(servers.keys())

counts = [
    len(servers[s])
    for s in seqs
]


plt.plot(seqs, counts, marker="o")

plt.xlabel("Sequence")
plt.ylabel("Active servers")
plt.title("Server elimination over time")

plt.grid()
plt.show()