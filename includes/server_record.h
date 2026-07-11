#ifndef SERVER_RECORD_H
#define SERVER_RECORD_H

class ServerRecord {
public:
    float rtt;
    float jitter;
    float min_latency, max_latency, avg_latency;
    float loss_percentage;
    
    ServerRecord() {};
};

#endif