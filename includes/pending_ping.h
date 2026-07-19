#pragma once

#include <chrono>

using namespace std::chrono;

class PendingPing {
public:
    int seq;
    steady_clock::time_point send_time;
    steady_clock::time_point timeout;
};