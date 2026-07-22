#pragma once

#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <iostream>
#include <cstdio>
#include <chrono>
#include <cerrno>
#include <cstring>
#include <vector>
#include <poll.h>
#include <algorithm>

#include "server.h"
#include "icmp_header.h"
#include "icmp_socket.h"
#include "ping_result.h"

using namespace std::chrono;

#define DEFAULT_INTERVAL_MS 100

class ICMPPing {
public:
    void set_interval(unsigned int value) { interval = milliseconds(value); }

    std::vector<PingResult> ping(Server& server, size_t count, float& elapsed);

    ICMPPing(ICMPSocket& raw_sock);

private:
    steady_clock::duration interval = milliseconds(DEFAULT_INTERVAL_MS);

    struct PendingPing {
        int seq;
        steady_clock::time_point send_time;
        steady_clock::time_point timeout;
    };

    std::vector<PendingPing> pending;
    std::vector<PingResult> results;

    steady_clock::time_point next_send_time;

    ICMPSocket* sock;

    void reset(size_t count);
    void send_all(Server& server, size_t count);
    int  calc_timeout();
    void receive_replies(Server& server);
    void expire_timeouts();
};