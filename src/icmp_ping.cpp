#include <cerrno>
#include <cstring>
#include <assert.h>
#include <vector>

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

void ICMPPing::increment_seq() {
    sequence++;
    hdr.un.echo.sequence = htons(sequence);
    hdr.checksum = 0;
    hdr.checksum = calculate_checksum(&hdr, sizeof(hdr));
}

void ICMPPing::init_socket() {
    raw_socket = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (raw_socket == -1) {
        throw std::runtime_error(std::string("socket() failed: ") + std::strerror(errno));
    }

    timeval timeout{ .tv_sec = 1, .tv_usec = 0 };
    int ret = setsockopt(raw_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    if (ret == -1) {
        throw std::runtime_error(std::string("setsockopt() failed: ") + strerror(errno));
    }
}

void ICMPPing::init_hdr() {
    sequence = 1;

    hdr.type = ICMP_ECHO;
    hdr.code = 0;
    hdr.un.echo.id = htons(id);
    hdr.un.echo.sequence = htons(sequence);
    hdr.checksum = 0;
    hdr.checksum = calculate_checksum(&hdr, sizeof(hdr));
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

int ICMPPing::send(Server& server) {
    send_time = std::chrono::steady_clock::now();

    int bytes_sent = sendto(raw_socket, &hdr, sizeof(hdr), 0, server.ipinfo->ai_addr, server.ipinfo->ai_addrlen);
    if (bytes_sent == -1) {
        throw std::runtime_error(std::string("sendto() failed: ") + strerror(errno));
    }

    return bytes_sent;
}

// ? maybe fragment this
ICMPPing::PingResult ICMPPing::receive() {
    char packet_buffer[1024]; // ip header
    sockaddr server_addr{};
    socklen_t server_addr_len = sizeof(server_addr);

    ssize_t bytes_received = 0;

    // while loops runs until timeout
    while (true) {
        bytes_received = recvfrom(raw_socket, packet_buffer, sizeof(packet_buffer), 0, &server_addr, &server_addr_len);

        if (bytes_received == -1) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                break;
            }
            throw std::runtime_error(std::string("recvfrom() failed: ") + strerror(errno));
        }

        if (bytes_received < sizeof(ip)) continue;

        ip* rcv_ip_hdr = reinterpret_cast<ip*>(packet_buffer);
        unsigned int offset = rcv_ip_hdr->ip_hl * 4;

        if (bytes_received < offset + sizeof(icmphdr)) continue;

        icmphdr* rcv_icmp_hdr = reinterpret_cast<icmphdr*>(packet_buffer + offset);

        if (ntohs(rcv_icmp_hdr->un.echo.id) == id &&
            ntohs(rcv_icmp_hdr->un.echo.sequence) == sequence &&
            rcv_icmp_hdr->type == ICMP_ECHOREPLY
            ) {
            recv_time = std::chrono::steady_clock::now();
            int rtt_us = std::chrono::duration_cast<std::chrono::microseconds>(recv_time - send_time).count();

            PingResult success{
                .status = PingStatus::Success,
                .bytes_received = bytes_received,
                .ttl = rcv_ip_hdr->ip_ttl,
                .rtt_us = rtt_us,
            };

            return success;
        }
    }

    return PingResult{
        .status = PingStatus::Timeout,
        .bytes_received = -1,
        .ttl = -1,
        .rtt_us = -1
    };
}

ICMPPing::ICMPPing() :
    raw_socket(-1),
    id(static_cast<uint16_t>(getpid())) {}

void ICMPPing::init() {
    this->init_socket();
    this->init_hdr();
}

void ICMPPing::ping(Server& server, size_t count) {
    resolve_hostname(server);

    printf("PING %s (%s)\n", server.hostname.c_str(), server.ip_str.c_str());

    std::vector<int> rtts(count, -1); // -1 for lost packet

    // todo IMPROVEMENT use non-blocking I/O
    for (size_t i = 0; i < count; i++) {
        int bytes_sent = send(server);
        PingResult result = receive();

        rtts[sequence - 1] = result.rtt_us;

        float rtt_ms = static_cast<float>(result.rtt_us) / 1000.;

        if (result.status == PingStatus::Success) {
            printf("%zu bytes from %s: icmp_seq=%u ttl=%u time=%.2f ms\n",
                result.bytes_received, server.ip_str.c_str(), sequence, result.ttl, rtt_ms
            );
        }

        increment_seq();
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