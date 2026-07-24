#include <sys/socket.h>
#include <netinet/in.h>
#include <cstring>
#include <string>
#include <stdexcept>
#include <unistd.h>
#include <iostream>

#include "icmp_socket.h"

ICMPSocket::ICMPSocket() {
    raw_socket = socket(AF_INET, SOCK_RAW | SOCK_NONBLOCK, IPPROTO_ICMP);
    if (raw_socket == -1) {
        throw std::runtime_error(std::string("socket() failed: ") + std::strerror(errno));
    }

    int massive_size = 104857600; // Force exactly 100 MB

    // Force Receive Buffer
    if (setsockopt(raw_socket, SOL_SOCKET, SO_RCVBUFFORCE, &massive_size, sizeof(massive_size)) < 0) {
        perror("Failed to force SO_RCVBUF");
    }

    // Force Send Buffer
    if (setsockopt(raw_socket, SOL_SOCKET, SO_SNDBUFFORCE, &massive_size, sizeof(massive_size)) < 0) {
        perror("Failed to force SO_SNDBUF");
    }

    // 4. Verify the actual buffer sizes granted by the kernel
    int actual_rcvbuf = 0;
    int actual_sndbuf = 0;
    socklen_t optlen = sizeof(actual_rcvbuf);

    getsockopt(raw_socket, SOL_SOCKET, SO_RCVBUF, &actual_rcvbuf, &optlen);
    getsockopt(raw_socket, SOL_SOCKET, SO_SNDBUF, &actual_sndbuf, &optlen);

    std::cout << "Actual Receive Buffer Size: " << actual_rcvbuf << " bytes\n";
    std::cout << "Actual Send Buffer Size:    " << actual_sndbuf << " bytes\n";
}

ICMPSocket::~ICMPSocket() {
    if (raw_socket != -1) {
        printf("Closing socket with fd=%d\n", raw_socket);
        close(raw_socket);
    }
}

void ICMPSocket::send(const Server& server, const icmphdr& hdr) const {
    int bytes_sent = sendto(raw_socket, &hdr, sizeof(hdr), 0, server.ipinfo->ai_addr, server.ipinfo->ai_addrlen);
    if (bytes_sent == -1) {
        throw std::runtime_error(std::string("sendto() failed: ") + strerror(errno));
    }
}

ReplyInfo ICMPSocket::receive() {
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

    if (received == -1) {
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            return ReplyInfo{.flag = -1};
        }
        throw std::runtime_error(std::string("recvfrom() failed: ") + strerror(errno));
    }

    if (received < sizeof(ip)) {
        return ReplyInfo{.flag = 0};
    }

    ip* rcv_ip_hdr = reinterpret_cast<ip*>(packet_buffer);
    unsigned int offset = rcv_ip_hdr->ip_hl * 4;

    if (received < offset + sizeof(icmphdr)) {
        return ReplyInfo{.flag = 0};
    }

    icmphdr* rcv_icmphdr = reinterpret_cast<icmphdr*>(packet_buffer + offset);

    return ReplyInfo{
        .flag = 1,
        .bytes = received,
        .id = rcv_icmphdr->un.echo.id,
        .seq = rcv_icmphdr->un.echo.sequence,
        .type = rcv_icmphdr->type,
        .ttl = rcv_ip_hdr->ip_ttl,
        .ip_addr = rcv_ip_hdr->ip_src.s_addr
    };
}