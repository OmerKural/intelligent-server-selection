#pragma once

#include <netinet/ip_icmp.h>

#include "server.h"

struct ReplyInfo {
    int flag;
    ssize_t bytes;
    uint16_t id;
    uint16_t seq;
    uint8_t type;
    uint8_t ttl;
    uint32_t ip_addr;
};

class ICMPSocket {
public:
    void send(const Server& server, const icmphdr& hdr) const;
    ReplyInfo receive();

    int const get() const { return raw_socket; }

    ICMPSocket();
    ~ICMPSocket();
    
private:
    int raw_socket;
};