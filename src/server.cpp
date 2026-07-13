#include "server.h"

Server::Server() : record(ServerRecord{}) {}

void Server::print_record(int flag) {
    printf("--- %s ping statistics ---\n", hostname.c_str());
    printf("%u packets transmitted, %u received, %.2f%% packet loss, time %.3fms\n",
        record.sent, record.received, record.loss_percentage, record.total_rtt_ms
    );
    if (flag == 0) {
        printf("rtt min/avg/max/jitter = %.3f/%.3f/%.3f/%.3f ms\n",
            record.min_rtt_ms, record.avg_rtt_ms, record.max_rtt_ms, record.jitter_ms
        );
    }
}