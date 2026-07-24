import re
from collections import defaultdict
import matplotlib.pyplot as plt

servers = defaultdict(list)

with open("output/log.txt") as f:
    for line in f:
        match = re.search(
            r"Host=(.*?), SEQ=(\d+), AVG_RTT=([\d.]+)",
            line
        )

        if match:
            host, seq, rtt = match.groups()

            servers[host].append(
                (int(seq), float(rtt) / 1000)  # convert us -> ms
            )


plt.figure(figsize=(14, 8))

for host, values in servers.items():
    seqs = [x[0] for x in values]
    rtts = [x[1] for x in values]

    plt.plot(
        seqs,
        rtts,
        marker=".",
        linewidth=1,
        label=host[:20]
    )


plt.xlabel("Sequence")
plt.ylabel("Average RTT (ms)")
plt.title("Server RTT convergence")
plt.grid()

# put legend outside
plt.legend(
    bbox_to_anchor=(1.05, 1),
    loc="upper left",
    fontsize=7
)

plt.tight_layout()
plt.show()