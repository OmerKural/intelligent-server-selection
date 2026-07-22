#include <poll.h> 

#include "ping_engine.h"

PingEngine::PingEngine(ServerPool& pool, ICMPSocket& sock) : sock(sock) {
    for (Server& server : pool) {
        sessions.push_back(PingSession(server, sock));
    }
}

void PingEngine::try_send(PingSession& session) {
    if (session.is_ready()) {
        session.send_ping();
    }
}

int PingEngine::calc_timeout() {
    steady_clock::time_point earliest_wake = steady_clock::time_point::max();
    
    for (PingSession& session : sessions) {
        earliest_wake = std::min(earliest_wake, session.next_wake());
    }
    
    steady_clock::time_point now = steady_clock::now();
    steady_clock::duration poll_timeout = earliest_wake - now;
    int poll_timeout_ms = duration_cast<milliseconds>(poll_timeout).count();
    if (poll_timeout_ms < 0) {
        poll_timeout_ms = 0;
    }

    return poll_timeout_ms;
}

void PingEngine::start() {
    bool all_done = false;
    while (!all_done) {
        for (PingSession& session : sessions) {
            try_send(session);
        }
        // poll ve ping_session ile eşleştir
        int poll_timeout_ms = calc_timeout();
        pollfd pfd{ .fd = sock.get(), .events = POLLIN };
        int ret_poll = poll(&pfd, 1, poll_timeout_ms);

        if (ret_poll == -1) {
            if (errno == EINTR) continue;
            throw std::runtime_error(std::string("poll() failed: ") + std::strerror(errno));
        }
        else if (ret_poll > 0 && (pfd.revents & POLLIN)) {
            // receive_replies(server);
        }
        else if (ret_poll == 0) {
            // expire_timeouts();
        }
    }
}