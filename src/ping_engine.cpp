#include <unistd.h>
#include <poll.h> 

#include "ping_engine.h"
#include "printer.h"

PingEngine::PingEngine(ServerPool& pool, ICMPSocket& sock) : sock(sock) {
    for (Server& server : pool) {
        sessions.push_back(PingSession(server, sock));
    }
}

int PingEngine::calc_timeout() {
    steady_clock::time_point earliest_wake = steady_clock::time_point::max();

    for (PingSession& session : sessions) {
        if (!session.is_done()) {
            earliest_wake = std::min(earliest_wake, session.next_wake());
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

void PingEngine::expire_timeouts() {
    steady_clock::time_point now = steady_clock::now();

    for (PingSession& session : sessions) {
        if (session.is_expired()) {
            session.expire();
        }
    }
}

void PingEngine::try_send() {
    for (PingSession& session : sessions) {
        if (session.is_ready() && !session.is_done()) {
            session.send();
        }
    }
}

void PingEngine::try_receive() {
    while (true) {
        ReplyInfo rcv = sock.receive();
        if (rcv.flag == -1) break;
        else if (rcv.flag == 0) continue;
        
        steady_clock::time_point receive_time = steady_clock::now();

        uint16_t id = static_cast<uint16_t>(getpid());
        if (ntohs(rcv.id) == id && rcv.type == ICMP_ECHOREPLY) {
            for (PingSession& session : sessions) {
                if (session.is_done()) continue;
                if (session.get_addr() == rcv.ip_addr && session.get_pending_seq() == ntohs(rcv.seq)) {
                    int rtt_us = duration_cast<microseconds>(receive_time - session.get_sent_at()).count();
                    PingResult res{ .is_received = true, .seq = ntohs(rcv.seq), .rtt_us = rtt_us};
                    session.receive(res);
                }
            }
        }
    }
}

bool PingEngine::all_sessions_done() {
    for (PingSession& session : sessions) {
        if (!session.is_done()) {
            return false;
        }
    }
    return true;
}

std::vector<std::vector<PingResult>> PingEngine::get_ping_results() {
    std::vector<std::vector<PingResult>> res;
    for (PingSession& session : sessions) {
        res.push_back(session.get_results());
    }
    return std::move(res);
}

void PingEngine::start() {
    while (!all_sessions_done()) {
        try_send();

        int poll_timeout_ms = calc_timeout();
        pollfd pfd{ .fd = sock.get(), .events = POLLIN };
        int ret_poll = poll(&pfd, 1, poll_timeout_ms);

        if (ret_poll == -1) {
            if (errno == EINTR) continue;
            throw std::runtime_error(std::string("poll() failed: ") + std::strerror(errno));
        }
        else if (ret_poll > 0 && (pfd.revents & POLLIN)) {
            try_receive();
        }
        else if (ret_poll == 0) {
            expire_timeouts();
        }
    }

    std::vector<std::vector<PingResult>> res = get_ping_results();
    for (std::vector<PingResult>& r : res) {
        printer::print_ping_results(r);
    }
}