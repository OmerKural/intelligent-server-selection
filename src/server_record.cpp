#include <algorithm>
#include <numeric>
#include <iostream>

#include "server_record.h"
#include "utils.h"

ServerRecord::ServerRecord() {}

// * RFC 4689 : "...jitter should be measured independently of packet loss."
// Average jitter is defined as the average value of the jitter of consecutive packet pairs.
float ServerRecord::calculate_jitter(const std::vector<PingResult>& valid) {
    int received = get_total_received();

    float res = 0;
    for (size_t i = 1; i < received; i++) {
        res += std::abs(valid[i].rtt_us - valid[i - 1].rtt_us);
    }
    res /= (received - 1);
    res /= 1000.0;
    
    return res;
}

int ServerRecord::calculate_loss(const std::vector<PingResult>& valid) {
    return std::count_if(
        valid.begin(), valid.end(),
        [](const PingResult& pr) { return pr.is_received == false; }
    );
}

std::pair<double, double> ServerRecord::calculate_minmax_rtt(const std::vector<PingResult>& valid) {
    auto [min_it, max_it] = std::minmax_element(
        valid.begin(), valid.end(),
        [](const PingResult& a, const PingResult& b) {
            return a.rtt_us < b.rtt_us;
        }
    );

    return std::make_pair(
        min_it->rtt_us / 1000.0,
        max_it->rtt_us / 1000.0
    );
}

double ServerRecord::calculate_total_rtt(const std::vector<PingResult>& valid) {
    return std::accumulate(
        valid.begin(), valid.end(),
        0.0,
        [](double total, const PingResult& pr) { return total + pr.rtt_us; }
    ) / 1000.0;
}

bool ServerRecord::calculate(const std::vector<PingResult>& results) {
    sent = results.size();
    loss = calculate_loss(results);

    int received = get_total_received();

    if (received == 0) {
        loss_percentage = 100;
        is_reachable = false;
        return false;
    }

    std::vector<PingResult> valid;
    for (const PingResult& r : results) {
        if (r.is_received) {
            valid.push_back(r);
        }
    }

    auto minmax = calculate_minmax_rtt(valid);
    min_rtt_ms = minmax.first;
    max_rtt_ms = minmax.second;

    jitter_ms = calculate_jitter(valid);

    total_rtt_ms = calculate_total_rtt(valid);

    avg_rtt_ms = total_rtt_ms / received;

    loss_percentage = 100.f * loss / sent;

    is_reachable = true;

    return true;
}