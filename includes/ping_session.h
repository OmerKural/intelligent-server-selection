#pragma once

#include <cstdint>
#include <vector>
#include <chrono>

#include "server.h"
#include "icmp_socket.h"

#define PING_COUNT 10
#define TIMEOUT_MS 500

using namespace std::chrono;

class PingSession {
public:
    PingSession(Server& server, ICMPSocket& sock);

    void send();
    void receive(PingResult& res);

    void expire();

    bool is_timed_out() const { return (steady_clock::now() >= timeout); }
    bool is_expired() const { return (is_timed_out() && pending); }
    bool is_ready() const { return (is_timed_out() && !pending); }
    bool is_done() const { return (done && !pending); }
    bool is_pending() const { return pending; }
    uint32_t get_ipaddr() const { return server.get_ipaddr(); }
    uint16_t get_pending_seq() const { return pending_seq; }
    std::vector<PingResult> move_results() { return std::move(results); }
    steady_clock::time_point next_wake() const { return timeout; }
    steady_clock::time_point get_sent_at() const { return sent_at; }
    double get_avg_rtt() const { return avg_rtt_info.second; }

private:
    std::vector<PingResult> results;

    const int count = PING_COUNT;

    const ICMPSocket& sock;
    const Server& server;

    steady_clock::time_point timeout;
    steady_clock::time_point sent_at;

    uint16_t seq;
    uint16_t pending_seq;

    std::pair<int, double> avg_rtt_info;

    bool done;
    bool pending;
};