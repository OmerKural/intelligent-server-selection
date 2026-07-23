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
    
    double min_rtt_ms = -1;
    double avg_rtt_ms = -1;
    double max_rtt_ms = -1;
    double jitter_ms = -1;
    double loss_percentage = -1;
    
    int get_received() const { return (sent - lost); };
    void calculate(const std::vector<PingResult>& results);
    
private:
    double calculate_jitter(const std::vector<PingResult>& valid);
    int calculate_loss(const std::vector<PingResult>& valid);
    std::pair<double, double> calculate_minmax_rtt(const std::vector<PingResult>& valid);
    double calculate_avg_rtt(const std::vector<PingResult>& valid);
};