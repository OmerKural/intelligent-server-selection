#include <unistd.h>

#include "icmp_ping.h"
#include "utils.h"
#include "server_pool.h"
#include "ping_result.h"
#include "printer.h"

void test_servers(ServerPool& pool, unsigned int interval) {
    ICMPSocket sock;
    sock.init();
    ICMPPing icmp(sock);

    icmp.set_interval(interval);

    for (Server& s : pool) {
        auto r = icmp.ping(s, 10);
        bool is_reachable = s.record.calculate(r);
        s.is_tested = true;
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

int main(int argc, char* argv[]) {
    const std::string servers_path = "data/servers.json";
    ServerPool pool;
    pool.load_from(servers_path);
    pool.load_history();

    std::string output_filename = "ranking.json";
    int ping_interval_ms = 500;
    int opt;

    bool do_test = false;
    bool do_rank = false;
    bool do_output = false;

    while ((opt = getopt(argc, argv, "tri:o:")) != -1) {
        switch (opt) {
        case 't':
            do_test = true;
            break;
        case 'r':
            do_rank = true;
            break;
        case 'i':
        {
            double value = std::stod(optarg);
            if (value < 0.05) {
                throw std::runtime_error("Interval can be set to minimum 0.05 s.");
            }
            ping_interval_ms = value * 1000;
            break;
        }
        case 'o':
            if (optarg != "") {
                output_filename = optarg;
            }
            do_output = true;
            break;
        default:
            exit(EXIT_FAILURE);
        }
    }

    if (do_test) {
        test_servers(pool, ping_interval_ms);
    }

    if (do_rank) {
        rank_servers(pool);
    }

    if (do_output) {
        pool.save_ranking("output/" + output_filename);
    }

    return 0;
}