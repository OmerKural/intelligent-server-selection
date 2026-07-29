#include <algorithm>
#include <numeric>
#include <iostream>

#include "server_record.h"
#include "utils.h"

// * RFC 4689 : "...jitter should be measured independently of packet loss."
// Average jitter is defined as the average value of the jitter of consecutive packet pairs.
// Moving average jitter calculated using Exponentially Weighted Moving Average (EWMA)
void ServerRecord::push(const PingResult& result) {
    sent++;
    if (!result.is_received) {
        lost++;
    }
    else { // packet received
        received++;

        double received_rtt_ms = result.rtt_us / 1000.0;
        if (received < 2) {
            jitter_ms = 0.0;
        }
        else {
            double abs_delay = abs(received_rtt_ms - last_rtt_ms);
            jitter_ms = jitter_ms + ((abs_delay - jitter_ms) / 16);
        }

        last_rtt_ms = received_rtt_ms;
        min_rtt_ms = std::min(min_rtt_ms, last_rtt_ms);
        max_rtt_ms = std::max(max_rtt_ms, last_rtt_ms);

        double total_rtt_ms = (received - 1) * avg_rtt_ms + last_rtt_ms;
        avg_rtt_ms = total_rtt_ms / received;
    }
    loss_pct = (100.0 * lost) / sent;
}