#include <unistd.h>
#include <cstdio>
#include <cstring>

#include "icmp_ping.h"
#include "utils.h"
#include "server_pool.h"
#include "ping_result.h"
#include "printer.h"

int main(int argc, char const* argv[])
{
    ICMPSocket sock;
    sock.init();
    ICMPPing icmp(sock);

    Server s("google.com");

    auto r = icmp.ping(s, 10);
    s.is_reachable = s.record.calculate(r);
    s.is_tested = true;
    printer::print_ping_results(s, r);
    printer::print_record(s.is_reachable, s.record);

    return 0;
}
