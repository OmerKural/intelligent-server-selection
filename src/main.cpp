#include <iostream>
#include <stdio.h>

#include "icmp_ping.h"
#include "utils.h"

int main() {

    ICMPPing icmp;
    icmp.init();

    const std::string servers_path = "data/servers.json";
    std::vector<Server> servers = load_servers(servers_path);

    icmp.ping(servers[0]);

    // for (Server& s : servers) {
    //     icmp.ping(s);
    // }

    return 0;
}