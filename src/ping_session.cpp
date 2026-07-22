#include "ping_session.h"

PingSession::PingSession(Server& server) : server(&server) {
    results = std::vector<PingResult>();
    timeout = steady_clock::now();
    seq = 0;
    is_done = false;
    is_pending = false;
}

bool PingSession::is_ready() {
    steady_clock::time_point now = steady_clock::now();
    return (now >= timeout);
}