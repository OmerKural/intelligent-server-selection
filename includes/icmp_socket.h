#pragma once

#include <netinet/ip_icmp.h>

#include "server.h"

class ICMPSocket {
public:
    void init();
    void cleanup();
    void send(const Server& server, const icmphdr& hdr) const;
    int receive(icmphdr& rcv_icmphdr);

    int get() { return raw_socket; }

    ICMPSocket();

private:
    int raw_socket;
};