#include <unistd.h>

#include "icmp_ping.h"
#include "utils.h"
#include "server_pool.h"
#include "ping_result.h"
#include "printer.h"

void test_servers(ServerPool &pool) {
    ICMPSocket sock;
    sock.init();
    ICMPPing icmp(sock);

    for (Server& s : pool) {
        auto r = icmp.ping(s, 10);
        bool is_reachable = s.record.calculate(r);
        printer::print_ping_results(s, r);
        printer::print_record(is_reachable, s.record);
        s.save_record();
    }
}

void rank_servers(ServerPool& pool) {
    pool.load_history();
    pool.rank();
    printer::print_ranking(pool);
}

//* sudo ./exe
// todo add flags
int main(int argc, char* argv[]) {
    const std::string servers_path = "data/servers.json";
    ServerPool pool;
    pool.load_from(servers_path);
    pool.load_history();

    int opt;

    while ((opt = getopt(argc, argv, "tr")) != -1) {
        switch (opt) {
        case 't':
            test_servers(pool);
            break;
        case 'r':
            rank_servers(pool);
            break;
        default:
            exit(-1);
        }
    }

    return 0;
}