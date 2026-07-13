#ifndef ICMP_PING_H
#define ICMP_PING_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <iostream>
#include <cstdio>
#include <chrono>

#include "server.h"

class ICMPPing {
public:
    ICMPPing();

    enum class PingStatus {
        Success,
        Timeout
    };

    void init();
    unsigned int ping(Server& server, int count);
    void cleanup();

private:
    int raw_socket;
    icmphdr hdr;
    const uint16_t id;
    uint16_t sequence;

    std::chrono::steady_clock::time_point send_time;
    std::chrono::steady_clock::time_point recv_time;

    unsigned int rtt_ms;

    uint16_t calculate_checksum(void* data, int len);

    void init_socket();
    void init_hdr();

    std::pair<sockaddr_storage, socklen_t> resolve_hostname(const char* hostname);

    void send(Server& server);
    PingStatus receive();
};

#endif