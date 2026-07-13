#include <cerrno>
#include <cstring>
#include <assert.h>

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
    // ! should change if ping -c n > 1
    sequence = 1;

    hdr.type = ICMP_ECHO;
    hdr.code = 0;
    hdr.un.echo.id = id;
    hdr.un.echo.sequence = sequence;
    hdr.checksum = 0;
    hdr.checksum = calculate_checksum(&hdr, sizeof(hdr));
}

std::pair<sockaddr*, socklen_t> ICMPPing::resolve_hostname(const char* hostname) {
    addrinfo hints{};
    addrinfo* ip_address;
    sockaddr_in socket_addr;

    // NOTE: ICMP packets don't need ports, hence the nullptr.
    int ret = getaddrinfo(hostname, nullptr, &hints, &ip_address);
    if (ret != 0) {
        throw std::runtime_error(std::string("getaddrinfo() failed: ") + gai_strerror(ret));
    }

    // ! what if we need to use ->ai_next ?
    std::pair<sockaddr*, socklen_t> destination = { ip_address->ai_addr, ip_address->ai_addrlen };

    freeaddrinfo(ip_address);

    return destination;
}

// ?: It's better to return the bytes_sent directly and do the error handling + print outside the function
void ICMPPing::send(Server& server) {
    auto [addr, addr_len] = resolve_hostname(server.url.c_str());

    send_time = std::chrono::steady_clock::now();

    int bytes_sent = sendto(raw_socket, &hdr, sizeof(hdr), 0, addr, addr_len);
    if (bytes_sent == -1) {
        throw std::runtime_error(std::string("sendto() failed: ") + strerror(errno));
    }

    else std::cout << bytes_sent << " bytes sent.\n";
}

/*
todo // fragment this and maybe add enum for errors...
todo // also dont do any printing inside a member function. do it inside main
*/
ICMPPing::PingStatus ICMPPing::receive() {
    char packet_buffer[1024]; // ip header
    sockaddr server_addr{};
    socklen_t server_addr_len = sizeof(server_addr);

    ssize_t bytes_received = 0;

    // while loops runs until timeout, guaranteed not to last forever.
    while (true) {
        bytes_received = recvfrom(raw_socket, packet_buffer, sizeof(packet_buffer), 0, &server_addr, &server_addr_len);

        if (bytes_received == -1) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                return PingStatus::Timeout;
            }
            throw std::runtime_error(std::string("recvfrom() failed: ") + strerror(errno));
        }
        
        if (bytes_received < sizeof(ip)) continue;
            
        ip* rcv_ip_hdr = reinterpret_cast<ip*>(packet_buffer);
        unsigned int offset = rcv_ip_hdr->ip_hl * 4;

        if (bytes_received < offset + sizeof(icmphdr)) continue;

        icmphdr* rcv_icmp_hdr = reinterpret_cast<icmphdr*>(packet_buffer + offset);

        if (rcv_icmp_hdr->un.echo.id == id &&
            rcv_icmp_hdr->un.echo.sequence == sequence &&
            rcv_icmp_hdr->type == ICMP_ECHOREPLY
            ) {
            recv_time = std::chrono::steady_clock::now();
            rtt_ms = std::chrono::duration_cast<std::chrono::milliseconds>(recv_time - send_time).count();

            break;
        }
    }

    std::cout << bytes_received << " bytes received.\n";
    
    return PingStatus::Success;
}

ICMPPing::ICMPPing()
    : id(static_cast<uint16_t>(getpid())) {}

void ICMPPing::init() {
    this->init_socket();
    this->init_hdr();
}

unsigned int ICMPPing::ping(Server& server) {
    send(server);
    receive();
    return rtt_ms;
}