#include "ping_session.h"
#include "icmp_header.h"
#include "output.h"
#include "utils.h"

PingSession::PingSession(Server& server, ICMPSocket& sock) : server(server), sock(sock) {
    results = std::vector<PingResult>(count);
    timeout = steady_clock::now();
    seq = 0;
    pending_seq = -1;
    avg_rtt_info = std::make_pair(0, 0.0);
    done = false;
    pending = false;
}

void PingSession::expire() {
    pending = false;
    results[pending_seq].is_received = false;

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

void PingSession::receive(PingResult& res) {
    pending = false;
    results[res.seq] = res;
    avg_rtt_info.second = (avg_rtt_info.second * avg_rtt_info.first + res.rtt_us) / (avg_rtt_info.first + 1);
    avg_rtt_info.first++;

    std::string log = std::format(
        "RCV INFO: Host={}, SEQ={}\n",
        server.host,
        seq
    );

    logger::log(log);
}