#pragma once

#include <vector>

#include "ping_result.h"

class ServerRecord {
public:
    int sent;
    int received;

    float min_rtt_ms, max_rtt_ms, avg_rtt_ms;
    float total_rtt_ms;
    float jitter_ms;
    float loss_percentage;

    bool is_reachable;

    ServerRecord();

    bool calculate(std::vector<PingResult>& results);
private:
    float calculate_jitter(std::vector<PingResult>& results);
};