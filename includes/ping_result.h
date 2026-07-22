#pragma once

#include <cstdint>

struct PingResult {
    bool is_received = false;
    int seq = -1;
    int bytes = -1;
    int ttl = -1;
    int rtt_us = -1;
};