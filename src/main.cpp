#include <iostream>

#include "../utils/utils.h"

int main() {
    const std::string servers_path = "data/servers.json";
    std::vector<server> servers = load_servers(servers_path);

    std::string cmd_template = "ping -c 1 ";
    for (server& s : servers) {
        std::string cmd = cmd_template + s.ip;
        system(cmd.c_str());
    }

    return 0;
}