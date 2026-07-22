#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <chrono>

#include "icmp_ping.h"
#include "utils.h"
#include "server_pool.h"
#include "ping_result.h"
#include "printer.h"

using namespace std::chrono;

int main(int argc, char const* argv[])
{
    ICMPSocket sock;
    sock.init();
    ICMPPing icmp(sock);

    Server s("google.com");

    float elapsed;
    
    auto r = icmp.ping(s, 10, elapsed);
    s.is_reachable = s.record.calculate(r);
    s.is_tested = true;
    printer::print_ping_results(s, r);
    printer::print_statistics(s.is_reachable, s.record, elapsed);

    return 0;
}
