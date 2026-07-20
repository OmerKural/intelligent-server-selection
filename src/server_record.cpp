#include <algorithm>
#include <numeric>
#include <iostream>

#include "server_record.h"
#include "utils.h"

ServerRecord::ServerRecord() {}

// * RFC 4689 : "...jitter should be measured independently of packet loss.""
// Average jitter is defined as the average value of the jitter of consecutive packet pairs.
float ServerRecord::calculate_jitter(std::vector<PingResult>& results) {
    std::vector<int> clean_rtts_ms(received);
    for (size_t i = 0, j = 0; i < sent; i++) {
        if (results[i].is_received) {
            clean_rtts_ms[j++] = results[i].rtt_us / 1000.f;
        }
    }

    float res = 0;
    for (size_t i = 1; i < received; i++) {
        res += std::abs(clean_rtts_ms[i] - clean_rtts_ms[i - 1]);
    }
    res /= (received - 1);

    return res;
}

bool ServerRecord::calculate(std::vector<PingResult>& results) {
    sent = results.size();
    int lost = std::count_if(
        results.begin(), results.end(),
        [](PingResult& pr) { return pr.is_received == false; }
    );
    received = sent - lost;

    if (received == 0) {
        loss_percentage = 100.f;
        is_reachable = false;
        return false;
    }

    min_rtt_ms = __INT_MAX__;
    for (size_t i = 0; i < sent; i++) {
        if (results[i].is_received) {
            float rtti_ms = results[i].rtt_us / 1000.f;
            min_rtt_ms = std::min(min_rtt_ms, rtti_ms);
        }
    }

    max_rtt_ms = std::max_element(
        results.begin(), results.end(),
        [](PingResult& r1, PingResult& r2) { return r1.rtt_us < r2.rtt_us; }
    )->rtt_us / 1000.f;

    jitter_ms = calculate_jitter(results);

    total_rtt_ms = std::accumulate(
        results.begin(), results.end(),
        0.0f,
        [](int total, PingResult& pr) { return total + pr.rtt_us; }
    ) / 1000.f;

    avg_rtt_ms = total_rtt_ms / received;

    loss_percentage = 100.f * lost / sent;

    is_reachable = true;

    return true;
}