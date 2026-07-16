#ifndef SERVER_RECORD_H
#define SERVER_RECORD_H

#include <vector>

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

    int calculate(std::vector<int>& rtts);
private:
    float calculate_jitter(std::vector<int>& rtts);
};

#endif