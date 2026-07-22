#pragma once

#include <netinet/ip_icmp.h>

#include "server.h"

struct ReplyInfo {
    int flag;
    uint16_t id;
    uint16_t seq;
    uint8_t type;
    uint32_t ip_addr;
};

class ICMPSocket {
public:
    void init();
    void cleanup();
    void send(const Server& server, const icmphdr& hdr) const;
    ReplyInfo receive();

    int get() { return raw_socket; }

    ICMPSocket();

private:
    int raw_socket;
};