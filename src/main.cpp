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

    ICMPPing icmp;
    icmp.init();

    const std::string servers_path = "data/servers.json";
    std::vector<Server> servers = load_servers(servers_path);

    Server sut{};
    sut.hostname = argv[1];
    icmp.ping(sut, c);

    icmp.cleanup();

    return 0;
}