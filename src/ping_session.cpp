#include "ping_session.h"
#include "icmp_header.h"
#include "output.h"
#include "utils.h"

PingSession::PingSession(Server& server, ICMPSocket& sock) : server(server), sock(sock) {
    results = std::vector<PingResult>(count);
    timeout = steady_clock::now();
    seq = 0;
    pending_seq = -1;
    done = false;
    pending = false;
}

void PingSession::expire() {
    pending = false;
    results[pending_seq].is_received = false;

    PingResult res{.is_received = false, .seq = pending_seq};
    server.push_result(res);

    std::string log = std::format("TIMEOUT INFO: Host={}, SEQ={}, TIME={}\n",
        server.host,
        seq,
        timestamp_ms()
    );
    logger::log(log);
}

void PingSession::send() {
    ICMPHeader hdr(seq);
    sock.send(server, hdr.get());
    sent_at = steady_clock::now();
    pending_seq = seq;
    timeout = steady_clock::now() + milliseconds(TIMEOUT_MS);
    pending = true;
    seq = seq + 1;

    if (seq >= count) {
        done = true;
        return;
    }

    std::string log = std::format(
        "SND INFO: Host={}, SEQ={}\n",
        server.host,
        seq
    );

    logger::log(log);
}

void PingSession::receive(const PingResult& res) {
    pending = false;
    results[res.seq] = res;
    server.push_result(res);

    std::string log = std::format(
        "RCV INFO: Host={}, SEQ={}\n",
        server.host,
        seq
    );

    logger::log(log);
}