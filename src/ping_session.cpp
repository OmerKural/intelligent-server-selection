#include "ping_session.h"
#include "icmp_header.h"
#include "output.h"
#include "utils.h"

PingSession::PingSession(Server& server, ICMPSocket& sock, size_t ping_cnt) :
    server(server),
    sock(sock),
    count(ping_cnt) {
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

    PingResult res{ .is_received = false, .seq = pending_seq };
    server.push_result(res);

    logger::log(
        "TIMEOUT INFO: Host={}, SEQ={}, TIME={}\n",
        server.host,
        seq,
        timestamp_ms()
    );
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

    logger::log(
        "SND INFO: Host={}, SEQ={}, TIME={}\n",
        server.host,
        seq,
        timestamp_ms()
    );
}

void PingSession::receive(const PingResult& res) {
    pending = false;
    results[res.seq] = res;
    server.push_result(res);

    logger::log(
        "RCV INFO: Host={}, SEQ={}, RTT_MS={}, AVG_RTT_MS={}, TIME={}\n",
        server.host,
        seq,
        res.rtt_us / 1000.0,
        server.record.avg_rtt_ms,
        timestamp_ms()
    );
}