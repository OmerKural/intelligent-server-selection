#pragma once

#include <vector>

struct PingResult {
    bool is_received = false;
    int seq = -1;
    int bytes = -1;
    int ttl = -1;
    int rtt_us = -1;
};

class ServerRecord {
public:
    int sent = 0;
    int lost = 0;

    double min_rtt_ms = 0;
    double avg_rtt_ms = 0;
    double max_rtt_ms = 0;
    double jitter_ms = 0;
    double loss_percentage = 0;

    ServerRecord();

    bool calculate(const std::vector<PingResult>& results);

    int get_total_received() { return (sent - lost); };
private:
    double calculate_jitter(const std::vector<PingResult>& valid);
    int calculate_loss(const std::vector<PingResult>& valid);
    std::pair<double, double> calculate_minmax_rtt(const std::vector<PingResult>& valid);
    double calculate_avg_rtt(const std::vector<PingResult>& valid);
};