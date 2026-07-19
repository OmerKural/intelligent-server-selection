#pragma once

#include <netinet/ip_icmp.h>

class ICMPHeader {
public:
    ICMPHeader(uint16_t seq);

    icmphdr* get() { return &hdr; }

private:
    icmphdr hdr;

    uint16_t calculate_checksum(void* data, int len);
};