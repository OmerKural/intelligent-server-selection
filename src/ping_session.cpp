#include "ping_session.h"
#include "icmp_header.h"

PingSession::PingSession(Server& server, ICMPSocket& sock) : server(server), sock(sock) {
    results = std::vector<PingResult>();
    timeout = steady_clock::now();
    seq = 0;
    all_done = false;
    is_pending = false;
}

bool PingSession::is_ready() {
    steady_clock::time_point now = steady_clock::now();
    return (now >= timeout && !is_pending);
}

void PingSession::send_ping() {
    ICMPHeader hdr(seq);
    sock.send(server, hdr.get());
    timeout = steady_clock::now() + milliseconds(TIMEOUT_MS);
    seq = seq + 1;
    is_pending = true;
}