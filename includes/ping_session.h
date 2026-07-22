#pragma once

#include <cstdint>
#include <vector>
#include <chrono>

#include "server.h"
#include "ping_result.h"
#include "icmp_socket.h"

#define PING_COUNT 10
#define TIMEOUT_MS 100

using namespace std::chrono;

class PingSession {
public:
    PingSession(Server& server, ICMPSocket& sock);
    
    void send_ping();

    bool is_ready();

    steady_clock::time_point next_wake() { return timeout; }

private:
    std::vector<PingResult> results;

    const int count = PING_COUNT;

    const ICMPSocket& sock;
    const Server& server;
    
    steady_clock::time_point timeout;

    uint16_t seq;
    bool all_done;
    bool is_pending;
};