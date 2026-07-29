#pragma once

#include <queue>

#include "server_pool.h"
#include "ping_session.h"
#include "icmp_socket.h"

#define DEFAULT_CANDIDATE_CNT 50

class PingEngine {
public:
    PingEngine(ServerPool& pool, ICMPSocket& sock, size_t given_cnt);

    void run();
    std::vector<PingSession*> move_candidates() const { return std::move(candidates); }

private:
    struct PingSessionCompare {
        bool operator()(const PingSession* a, const PingSession* b) const {
            double x = a->get_avg_rtt();
            double y = b->get_avg_rtt();
            if (x == 0) {
                x = INT_MAX;
            }
            if (y == 0){
                y = INT_MAX;
            }
            return x > y;
        }
    };

    std::vector<PingSession> sessions;
    std::priority_queue<PingSession*, std::vector<PingSession*>, PingSessionCompare> session_heap;
    std::vector<PingSession*> warmup;
    std::vector<PingSession*> candidates;

    const size_t candidate_cnt;

    ICMPSocket& sock;

    void ping(std::vector<PingSession*>& s);
    void pull_candidates();
    void push_candidates();

    void try_send(std::vector<PingSession*>& s);
    void try_receive(std::vector<PingSession*>& s);

    bool all_candidates_done();

    size_t determine_candidate_cnt(ServerPool& pool, size_t given_cnt);
    int calc_timeout(std::vector<PingSession*>& s);
    void expire_timeouts(std::vector<PingSession*>& s);
};