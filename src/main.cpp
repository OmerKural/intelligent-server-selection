#include "icmp_ping.h"
#include "utils.h"

// sudo ./exe hostname count
int main(int argc, char* argv[]) {
    if (argc != 3) {
        throw std::runtime_error("Usage: sudo ./path <hostname> <count>");
    }

    int c = std::stoi(argv[2]);

    if (c <= 0) {
        throw std::runtime_error("<count> must be greater than zero.");
    }

    
    const std::string servers_path = "data/servers.json";
    std::vector<Server> servers = load_servers(servers_path);
    
    for (Server& s : servers) {
        // ! Do you really need to create a new icmp object for each ping?
        ICMPPing icmp;
        icmp.init();
        icmp.ping(s, 10);
        s.save_record();
        icmp.cleanup();
    }


    return 0;
}