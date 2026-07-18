#include <cerrno>
#include <cstring>
#include <assert.h>
#include <vector>
#include <poll.h>
#include <algorithm>

#include "icmp_ping.h"

/* Copy pasted. */
uint16_t ICMPPing::calculate_checksum(void* data, int len) {
    uint16_t* buf = static_cast<uint16_t*>(data);
    uint32_t sum = 0;

    for (; len > 1; len -= 2)
        sum += *buf++;

    if (len == 1)
        sum += *reinterpret_cast<uint8_t*>(buf);

    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    return static_cast<uint16_t>(~sum);
}

void ICMPPing::init_socket() {
    raw_socket = socket(AF_INET, SOCK_RAW | SOCK_NONBLOCK, IPPROTO_ICMP);
    if (raw_socket == -1) {
        throw std::runtime_error(std::string("socket() failed: ") + std::strerror(errno));
    }
}

icmphdr ICMPPing::build_hdr(uint16_t seq) {
    icmphdr hdr{};

    hdr.type = ICMP_ECHO;
    hdr.code = 0;
    hdr.un.echo.id = htons(id);
    hdr.un.echo.sequence = htons(seq);
    hdr.checksum = 0;
    hdr.checksum = calculate_checksum(&hdr, sizeof(hdr));

    return hdr;
}

void ICMPPing::resolve_hostname(Server& server) {
    addrinfo hints{ .ai_family = AF_INET }; // * IPV4 but may also get IPV6... Must fix

    // NOTE: ICMP packets don't need ports, hence the nullptr.
    int res = getaddrinfo(server.hostname.c_str(), nullptr, &hints, &server.ipinfo);
    if (res != 0) {
        throw std::runtime_error(std::string("getaddrinfo() failed: ") + gai_strerror(res));
    }

    sockaddr_in* ipv4 = reinterpret_cast<sockaddr_in*>(server.ipinfo->ai_addr);
    char ip_str_buffer[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ipv4->sin_addr, ip_str_buffer, sizeof(ip_str_buffer));
    server.ip_str = ip_str_buffer;
}

void ICMPPing::send(Server& server, const icmphdr& hdr) {
    int bytes_sent = sendto(raw_socket, &hdr, sizeof(hdr), 0, server.ipinfo->ai_addr, server.ipinfo->ai_addrlen);
    if (bytes_sent == -1) {
        throw std::runtime_error(std::string("sendto() failed: ") + strerror(errno));
    }
}

ICMPPing::ICMPPing() :
    raw_socket(-1),
    id(static_cast<uint16_t>(getpid())) {}

void ICMPPing::init() {
    this->init_socket();
}

void ICMPPing::ping(Server& server, size_t count) {
    resolve_hostname(server);

    printf("PING %s (%s)\n", server.hostname.c_str(), server.ip_str.c_str());

    std::vector<int> rtts(count, -1); // -1 for lost packet

    struct PendingPing {
        int seq;
        std::chrono::steady_clock::time_point send_time;
        std::chrono::steady_clock::time_point timeout;
    };

    using namespace std::chrono;

    std::vector<PendingPing> pending;
    steady_clock::duration interval = milliseconds(30);
    steady_clock::time_point next_send_time = steady_clock::now();
    int seq = 0;
    while (seq < count || !pending.empty()) {
        // send next ping
        steady_clock::time_point now = steady_clock::now();
        if (seq < count && now >= next_send_time) {
            icmphdr hdr = build_hdr(seq);
            send(server, hdr);
            PendingPing p{
                .seq = seq,
                .send_time = now,
                .timeout = now + interval
            };
            pending.push_back(p);
            seq++;
            next_send_time = now + interval;
        }

        // calculate timeout
        steady_clock::time_point wake_at = next_send_time;
        if (!pending.empty()) {
            steady_clock::time_point earliest_timeout = pending.front().timeout;
            wake_at = min(wake_at, earliest_timeout);
        }

        steady_clock::duration poll_timeout = wake_at - now;
        int poll_timeout_ms = duration_cast<milliseconds>(poll_timeout).count();
        if (poll_timeout_ms < 0) {
            poll_timeout_ms = 0;
        }

        // poll
        pollfd pfd{
            .fd = raw_socket,
            .events = POLLIN
        };

        int ret_poll = poll(&pfd, 1, poll_timeout_ms);

        if (ret_poll == -1) {
            if (errno == EINTR) continue;
            throw std::runtime_error(std::string("poll() failed: ") + std::strerror(errno));
        }
        else if (ret_poll > 0 && (pfd.revents & POLLIN)) {
            // receive
            // while loops runs until socket buffer is empty
            while (true) {
                char packet_buffer[1024]; // ip header
                sockaddr server_addr{};
                socklen_t server_addr_len = sizeof(server_addr);

                ssize_t received = recvfrom(
                    raw_socket,
                    packet_buffer,
                    sizeof(packet_buffer),
                    0,
                    &server_addr,
                    &server_addr_len
                );

                steady_clock::time_point receive_time = steady_clock::now();

                if (received == -1) {
                    if (errno == EWOULDBLOCK || errno == EAGAIN) {
                        break;
                    }
                    throw std::runtime_error(std::string("recvfrom() failed: ") + strerror(errno));
                }

                if (received < sizeof(ip)) continue;

                ip* rcv_ip_hdr = reinterpret_cast<ip*>(packet_buffer);
                unsigned int offset = rcv_ip_hdr->ip_hl * 4;

                if (received < offset + sizeof(icmphdr)) continue;

                icmphdr* rcv_icmp_hdr = reinterpret_cast<icmphdr*>(packet_buffer + offset);

                if (ntohs(rcv_icmp_hdr->un.echo.id) == id && rcv_icmp_hdr->type == ICMP_ECHOREPLY) {
                    uint16_t received_seq = ntohs(rcv_icmp_hdr->un.echo.sequence);
                    auto found = std::find_if(pending.begin(), pending.end(),
                        [received_seq](const PendingPing& p) {
                            return received_seq == p.seq;
                        }
                    );

                    if (found != pending.end()) {
                        rtts[received_seq] = duration_cast<microseconds>(receive_time - found->send_time).count();
                        pending.erase(found);
                        printf("%zu bytes from %s: icmp_seq=%u ttl=tbd time=%.2f ms\n",
                            received, server.ip_str.c_str(), received_seq, /*result.ttl,*/ rtts[received_seq]/1000.f
                        );
                    }
                }
            }
        }
        else if (ret_poll == 0) {
            steady_clock::time_point now = steady_clock::now();

            while (!pending.empty() && pending.front().timeout <= now) {
                rtts[pending.front().seq] = -1;
                pending.erase(pending.begin());
            }
        }
    }

    for (size_t i = 0; i < count; i++) {
        if (rtts[i] != -1) std::cout << '!';
        else std::cout << '.';
    }
    std::cout << '\n';

    int flag = server.record.calculate(rtts);
    server.print_record(flag);

    freeaddrinfo(server.ipinfo);
}

void ICMPPing::cleanup() {
    if (raw_socket != -1) {
        close(raw_socket);
    }
}