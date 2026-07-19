#include "icmp_ping.h"

ICMPPing::ICMPPing(ICMPSocket& raw_sock) {
    pending = std::vector<PendingPing>();

    next_send_time = steady_clock::now();

    this->sock = &raw_sock;
}

void ICMPPing::reset(size_t count) {
    rtts = std::vector<int>(count, -1);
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

void ICMPPing::send_next(Server& server, uint16_t& seq, size_t count) {
    steady_clock::time_point now = steady_clock::now();
    if (seq < count && now >= next_send_time) {
        ICMPHeader hdr(seq);
        sock->send(server, *hdr.get());
        PendingPing p{
            .seq = seq,
            .send_time = now,
            .timeout = now + interval
        };
        pending.push_back(p);
        seq++;
        next_send_time = now + interval;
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
                rtts[received_seq] = duration_cast<microseconds>(receive_time - found->send_time).count();
                pending.erase(found);
                printf("%zu bytes from %s: icmp_seq=%u ttl=tbd time=%.2f ms\n",
                    received, server.ip_str.c_str(), received_seq, /*result.ttl,*/ rtts[received_seq] / 1000.f
                );
            }
        }
    }
}

void ICMPPing::expire_timeouts() {
    steady_clock::time_point now = steady_clock::now();

    while (!pending.empty() && pending.front().timeout <= now) {
        rtts[pending.front().seq] = -1;
        pending.erase(pending.begin());
    }
}

void ICMPPing::report(Server& server, size_t count) {
    for (size_t i = 0; i < count; i++) {
        if (rtts[i] != -1) std::cout << '!';
        else std::cout << '.';
    }
    std::cout << '\n';

    int flag = server.record.calculate(rtts);
    server.print_record(flag);
}

void ICMPPing::ping(Server& server, size_t count) {
    reset(count);

    printf("PING %s (%s)\n", server.hostname.c_str(), server.ip_str.c_str());

    uint16_t seq = 0;
    while (seq < count || !pending.empty()) {
        send_next(server, seq, count);

        // poll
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

    report(server, count);
    freeaddrinfo(server.ipinfo);
}