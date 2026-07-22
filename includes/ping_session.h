#pragma once

#include <sys/socket.h>
#include <cstdint>
#include <vector>
#include <chrono>

#include "server.h"
#include "ping_result.h"
#include "icmp_socket.h"

using namespace std::chrono;

class PingSession {
public:
    PingSession(Server& server);
    
    void send_ping();

    bool is_ready();

private:
    std::vector<PingResult> results;
    
    Server* server;
    
    steady_clock::time_point timeout;

    uint16_t seq;
    bool is_done;
    bool is_pending;

};