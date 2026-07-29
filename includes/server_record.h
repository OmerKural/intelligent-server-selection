#pragma once

#include <vector>
#include <cstdint>
#include <climits>

struct PingResult {
    bool is_received = false;
    uint16_t seq = -1;
    ssize_t bytes = -1;
    uint8_t ttl = -1;
    int rtt_us = -1;
};

class ServerRecord {
public:
    int sent = 0;
    int lost = 0;
    int received = 0;
    double loss_pct = 0;

    double last_rtt_ms = -1;

    double min_rtt_ms = INT_MAX;
    double avg_rtt_ms = 0;
    double max_rtt_ms = -1;
    double jitter_ms = 0;

    void push(const PingResult& result);
};