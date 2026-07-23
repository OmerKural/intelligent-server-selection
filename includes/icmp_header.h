#pragma once

#include <netinet/ip_icmp.h>

class ICMPHeader {
public:
    ICMPHeader(uint16_t seq);

    const icmphdr& get() const { return hdr; }

private:
    icmphdr hdr;

    uint16_t const calculate_checksum(void* data, int len) const;
};