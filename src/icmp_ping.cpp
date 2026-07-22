#include "icmp_ping.h"

ICMPPing::ICMPPing(ICMPSocket& raw_sock) {
    pending = std::vector<PendingPing>();
    next_send_time = steady_clock::now();
    sock = &raw_sock;
}

void ICMPPing::reset(size_t count) {
    results = std::vector<PingResult>(count, PingResult());
}

int ICMPPing::calc_timeout() {
    steady_clock::time_point wake_at = next_send_time;
    if (!pending.empty()) {
        steady_clock::time_point earliest_timeout = pending.front().timeout;
        wake_at = min(wake_at, earliest_timeout);
    }

    steady_clock::time_point now = steady_clock::now();
    steady_clock::duration poll_timeout = wake_at - now;
    int poll_timeout_ms = duration_cast<milliseconds>(poll_timeout).count();
    if (poll_timeout_ms < 0) {
        poll_timeout_ms = 0;
    }

    return poll_timeout_ms;
}

void ICMPPing::send_all(Server& server, size_t count) {
    uint16_t seq = 0;
    while (seq < count) {
        steady_clock::time_point now = steady_clock::now();
        ICMPHeader hdr(seq);
        sock->send(server, *hdr.get());
        PendingPing p{
            .seq = seq,
            .send_time = now,
            .timeout = now + interval
        };
        pending.push_back(p);
        seq++;
    }
}

void ICMPPing::receive_replies(Server& server) {
    // while loops runs until socket buffer is empty
    while (true) {
        icmphdr rcv_icmphdr{};
        int received = sock->receive(rcv_icmphdr);
        if (received == -1) break;
        else if (received == 0) continue;

        steady_clock::time_point receive_time = steady_clock::now();

        uint16_t id = static_cast<uint16_t>(getpid());
        if (ntohs(rcv_icmphdr.un.echo.id) == id && rcv_icmphdr.type == ICMP_ECHOREPLY) {
            uint16_t received_seq = ntohs(rcv_icmphdr.un.echo.sequence);
            auto found = std::find_if(pending.begin(), pending.end(),
                [received_seq](const PendingPing& p) {
                    return received_seq == p.seq;
                }
            );

            if (found != pending.end()) {
                results[received_seq].is_received = true;
                results[received_seq].seq = received_seq;
                results[received_seq].bytes = received;
                results[received_seq].rtt_us = duration_cast<microseconds>(receive_time - found->send_time).count();
                pending.erase(found);
            }
        }
    }
}

void ICMPPing::expire_timeouts() {
    steady_clock::time_point now = steady_clock::now();

    while (!pending.empty() && pending.front().timeout <= now) {
        results[pending.front().seq].is_received = false;
        pending.erase(pending.begin());
    }
}

std::vector<PingResult> ICMPPing::ping(Server& server, size_t count, float& elapsed) {
    reset(count);

    steady_clock::time_point before = steady_clock::now();

    send_all(server, count);

    uint16_t seq = 0;
    while (!pending.empty()) {
        
        int poll_timeout_ms = calc_timeout();
        pollfd pfd{ .fd = sock->get(), .events = POLLIN };
        int ret_poll = poll(&pfd, 1, poll_timeout_ms);

        if (ret_poll == -1) {
            if (errno == EINTR) continue;
            throw std::runtime_error(std::string("poll() failed: ") + std::strerror(errno));
        }
        else if (ret_poll > 0 && (pfd.revents & POLLIN)) {
            receive_replies(server);
        }
        else if (ret_poll == 0) {
            expire_timeouts();
        }
    }

    steady_clock::time_point after = steady_clock::now();
    
    elapsed = duration_cast<milliseconds>(after - before).count();
    
    freeaddrinfo(server.ipinfo);

    return std::move(results);
}