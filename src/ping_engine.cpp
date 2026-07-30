#include <unistd.h>
#include <poll.h> 
#include <iostream>

#include "ping_engine.h"

PingEngine::PingEngine(ServerPool& pool, ICMPSocket& sock, size_t given_cnt, size_t ping_cnt) :
    sock(sock),
    candidate_cnt(determine_candidate_cnt(pool, given_cnt)) {
    sessions.reserve(pool.size());
    warmup.reserve(pool.size());
    for (Server& server : pool) {
        sessions.emplace_back(server, sock, ping_cnt);
        warmup.emplace_back(&sessions.back());
    }
}

size_t PingEngine::determine_candidate_cnt(ServerPool& pool, size_t given_cnt) {
    if (given_cnt > pool.size()) {
        printf(
            "WARNING: Provided candidate count {%ld} is larger than the server pool size {%ld}.\n"
            "Using server pool size {%ld} as the candidate count.",
            given_cnt, pool.size(), pool.size()
        );
        return pool.size();
    }
    else {
        return given_cnt;
    }
}

int PingEngine::calc_timeout(std::vector<PingSession*>& s) {
    steady_clock::time_point earliest_wake = steady_clock::time_point::max();

    for (PingSession* session : s) {
        if (!session->is_done()) {
            earliest_wake = std::min(earliest_wake, session->next_wake());
        }
    }

    steady_clock::time_point now = steady_clock::now();
    steady_clock::duration poll_timeout = earliest_wake - now;
    int poll_timeout_ms = duration_cast<milliseconds>(poll_timeout).count();
    if (poll_timeout_ms < 0) {
        poll_timeout_ms = 0;
    }

    return poll_timeout_ms;
}

void PingEngine::expire_timeouts(std::vector<PingSession*>& s) {
    for (PingSession* session : s) {
        if (session->is_expired()) {
            session->expire();
        }
    }
}

void PingEngine::try_send(std::vector<PingSession*>& s) {
    for (PingSession* session : s) {
        if (session->is_ready() && !session->is_done()) {
            session->send();
        }
    }
}

void PingEngine::try_receive(std::vector<PingSession*>& s) {
    while (true) {
        ReplyInfo rcv = sock.receive();
        if (rcv.flag == -1) break;
        else if (rcv.flag == 0) continue;

        steady_clock::time_point receive_time = steady_clock::now();

        uint16_t id = static_cast<uint16_t>(getpid());
        if (ntohs(rcv.id) == id && rcv.type == ICMP_ECHOREPLY) {
            for (PingSession* session : s) {
                if (session->is_done()) continue;
                if (session->get_ipaddr() == rcv.ip_addr && session->get_pending_seq() == ntohs(rcv.seq)) {
                    int rtt_us = duration_cast<microseconds>(receive_time - session->get_sent_at()).count();
                    PingResult res{
                        .is_received = true,
                        .seq = ntohs(rcv.seq),
                        .bytes = rcv.bytes,
                        .ttl = rcv.ttl,
                        .rtt_us = rtt_us
                    };
                    session->receive(res);
                }
            }
        }
    }
}

bool PingEngine::all_candidates_done() {
    for (PingSession* c : candidates) {
        if (!c->is_done()) {
            return false;
        }
    }
    return true;
}

void PingEngine::pull_candidates() {
    assert(candidates.empty());
    for (size_t i = 0; i < candidate_cnt; i++) {
        PingSession* s = session_heap.top();
        session_heap.pop();
        candidates.push_back(s);
    }
}

void PingEngine::push_candidates() {
    assert(candidate_cnt == candidates.size());
    for (size_t i = 0; i < candidate_cnt; i++) {
        PingSession* s = candidates.back();
        session_heap.push(s);
        candidates.pop_back();
    }
}

void PingEngine::ping(std::vector<PingSession*>& s) {
    try_send(s);

    int poll_timeout_ms = calc_timeout(s);
    pollfd pfd{ .fd = sock.get(), .events = POLLIN };
    int ret_poll = poll(&pfd, 1, poll_timeout_ms);

    if (ret_poll == -1 && errno != EINTR) {
        throw std::runtime_error(std::string("poll() failed: ") + std::strerror(errno));
    }
    else if (ret_poll > 0 && (pfd.revents & POLLIN)) {
        try_receive(s);
    }
    else if (ret_poll == 0) {
        expire_timeouts(s);
    }
}

void PingEngine::run() {
    for (size_t i = 0; i < 3; i++) {
        ping(warmup);
    }

    for (PingSession* ps : warmup) {
        session_heap.push(ps);
    }

    pull_candidates();

    while (!all_candidates_done()) {
        ping(candidates);
        push_candidates();
        pull_candidates();
    }
}