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

    struct PingResult {
        PingStatus status;
        ssize_t bytes_received;
        int ttl;
        int rtt_us;
    };

    void init();
    void ping(Server& server, int count);
    void cleanup();

private:
    int raw_socket;

    const uint16_t id;
    uint16_t sequence;
    icmphdr hdr;

    static constexpr PingResult PING_TIMEOUT{
        .status = PingStatus::Timeout,
        .bytes_received = -1,
        .ttl = -1,
        .rtt_us = -1
    };

    std::chrono::steady_clock::time_point send_time;
    std::chrono::steady_clock::time_point recv_time;

    uint16_t calculate_checksum(void* data, int len);
    void increment_seq();

    void init_socket();
    void init_hdr();

    void resolve_hostname(Server& server);

    int send(Server& server);
    PingResult receive();
};

#endif