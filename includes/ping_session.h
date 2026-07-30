#pragma once

#include <cstdint>
#include <vector>
#include <chrono>

#include "server.h"
#include "icmp_socket.h"

#define DEFAULT_PING_COUNT 10
#define TIMEOUT_MS 500

using namespace std::chrono;

class PingSession {
public:
    PingSession(Server& server, ICMPSocket& sock, size_t ping_cnt);

    void send();
    void receive(const PingResult& res);

    void expire();

    bool is_timed_out() const { return (steady_clock::now() >= timeout); }
    bool is_expired() const { return (is_timed_out() && pending); }
    bool is_ready() const { return (is_timed_out() && !pending); }
    bool is_done() const { return (done && !pending); }
    bool is_pending() const { return pending; }
    bool is_unreachable() const { return !server.is_reachable; }
    uint32_t get_ipaddr() const { return server.get_ipaddr(); }
    uint16_t get_pending_seq() const { return pending_seq; }
    std::vector<PingResult> move_results() { return std::move(results); }
    steady_clock::time_point next_wake() const { return timeout; }
    steady_clock::time_point get_sent_at() const { return sent_at; }
    double get_score() const { return server.get_score(); }
    Server& get_server() const { return server; }

private:
    std::vector<PingResult> results;

    const int count;

    const ICMPSocket& sock;
    Server& server;

    steady_clock::time_point timeout;
    steady_clock::time_point sent_at;

    uint16_t seq;
    uint16_t pending_seq;

    bool done;
    bool pending;
};