#ifndef SERVER_PERFORMANCE_H
#define SERVER_PERFORMANCE_H

class server_performance {
private:
    float rtt; // ping
    float jitter;
    float min_latency, max_latency, avg_latency;
    float loss_percentage;
public:
    server_performance() {};
};

#endif