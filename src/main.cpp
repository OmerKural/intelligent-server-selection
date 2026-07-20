#include "icmp_ping.h"
#include "utils.h"
#include "server_pool.h"
#include "ping_result.h"
#include "printer.h"

//* sudo ./exe hostname count
// todo add flags
int main(int argc, char* argv[]) {
    // if (argc != 3) {
    //     throw std::runtime_error("Usage: sudo ./path <hostname> <count>");
    // }

    // int c = std::stoi(argv[2]);

    // if (c <= 0) {
    //     throw std::runtime_error("<count> must be greater than zero.");
    // }

    const std::string servers_path = "data/servers.json";
    ServerPool pool;
    pool.load_from(servers_path);

    ICMPSocket sock;
    sock.init();
    
    for (Server& s : pool) {
        // !Do you really need to create a new icmp object for each ping ?
        ICMPPing icmp(sock);
        auto r = icmp.ping(s, 10);        
        bool is_reachable = s.record.calculate(r);
        printer::print_ping_results(s, r);
        printer::print_record(is_reachable, s.record);
        s.save_record();
    }

    pool.rank();

    pool.pretty_print();

    return 0;
}