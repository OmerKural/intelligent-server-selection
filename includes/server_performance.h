#ifndef SERVER_PERFORMANCE_H
#define SERVER_PERFORMANCE_H

class ServerPerformance {
private:
    float rtt; // ping
    float jitter;
    float min_latency, max_latency, avg_latency;
    float loss_percentage;
public:
    ServerPerformance() {};
};

#endif