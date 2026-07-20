#pragma once

#include <cstdint>

class PingResult {
public:
    bool is_received;
    int seq;
    int bytes;
    int ttl;
    int rtt_us;

    PingResult() : seq(-1), bytes(-1), ttl(-1), rtt_us(-1), is_received(false) {}
};