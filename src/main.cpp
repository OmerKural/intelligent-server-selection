#include <iostream>

#include "../utils/utils.h"

int main() {
    const std::string servers_path = "data/servers.json";
    std::vector<server> servers = load_servers(servers_path);

    std::cout << servers[0].id << '\n';
    return 0;
}


