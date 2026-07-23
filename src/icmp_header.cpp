#include <unistd.h>

#include "icmp_header.h"

/* Copy pasted. */
uint16_t const ICMPHeader::calculate_checksum(void* data, int len) const {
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

ICMPHeader::ICMPHeader(uint16_t seq) {
    hdr = icmphdr{};

    hdr.type = ICMP_ECHO;
    hdr.code = 0;
    hdr.un.echo.id = htons(static_cast<uint16_t>(getpid()));
    hdr.un.echo.sequence = htons(seq);
    hdr.checksum = 0;
    hdr.checksum = calculate_checksum(&hdr, sizeof(hdr));
}