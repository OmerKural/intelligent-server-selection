#pragma once

#include <vector>

#include "ping_result.h"

class ServerRecord {
public:
    int sent = 0;
    int received = 0;

    float min_rtt_ms = 0.f, max_rtt_ms = 0.f, avg_rtt_ms = 0.f;
    float total_rtt_ms = 0.f;
    float jitter_ms = 0.f;
    float loss_percentage = 0.f;

    bool is_reachable = false;

    ServerRecord();

    bool calculate(std::vector<PingResult>& results);
private:
    float calculate_jitter(std::vector<PingResult>& results);
};