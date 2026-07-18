#pragma once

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

    void init();
    void ping(Server& server, size_t count);
    void cleanup();

private:
    int raw_socket;

    const uint16_t id;

    uint16_t calculate_checksum(void* data, int len);

    void init_socket();
    icmphdr build_hdr(uint16_t seq);

    void resolve_hostname(Server& server);

    void send(Server& server, const icmphdr& hdr);
};