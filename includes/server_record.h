#pragma once

#include <vector>

#include "ping_result.h"

class ServerRecord {
public:
    int sent = 0;
    int loss = 0;

    double min_rtt_ms = 0, max_rtt_ms = 0, avg_rtt_ms = 0;
    double total_rtt_ms = 0;
    double jitter_ms = 0;
    double loss_percentage = 0;

    bool is_reachable = false;

    ServerRecord();

    bool calculate(const std::vector<PingResult>& results);

    int get_total_received() { return (sent - loss); };
private:
    float calculate_jitter(const std::vector<PingResult>& valid);
    int calculate_loss(const std::vector<PingResult>& valid);
    std::pair<double, double> calculate_minmax_rtt(const std::vector<PingResult>& valid);
    double calculate_total_rtt(const std::vector<PingResult>& valid);
};