#include "dns_resolver.h"
#include "server.h"
#include "utils.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <format>

DNSResolver::DNSResolver(const std::string& cc) :
    dns_cache_path(CACHE_DIR + cc + ".json"),
    cc(cc) {
    dns_cache = parse_json(dns_cache_path);
}

int DNSResolver::resolve(Server& server) {
    if (dns_cache.find(server.host) == dns_cache.end()) {
        return resolve_hostname(server);
    }

    json entry = dns_cache[server.host];

    if (!entry["is_reachable"]) {
        unreachable.push_back(server);
        return -1;
    }

    if (timestamp_ms() > entry["expires"]) {
        expired.push_back(server);
        return -1;
    }

    int cached_family = entry["family"];
    std::string cached_ip_str = entry["ip"];

    sockaddr_in addr_buff{};
    addr_buff.sin_family = cached_family;

    if (inet_pton(cached_family, cached_ip_str.c_str(), &addr_buff.sin_addr) != 1) {
        std::cout << "\nCACHE: Cached ip ({}) is invalid. Trying to resolve..";
        return resolve_hostname(server);
    }

    memcpy(&server.addr, &addr_buff, sizeof(addr_buff));

    server.addr_len = sizeof(addr_buff);
    server.ip_addr = addr_buff.sin_addr;
    server.ip_str = cached_ip_str;

    return 0;
}

int DNSResolver::resolve_hostname(Server& server) {
    addrinfo* result;
    addrinfo hints{ .ai_family = AF_INET };

    json entry;

    // NOTE: ICMP packets don't need ports, hence the nullptr.
    int res = getaddrinfo(server.host.c_str(), nullptr, &hints, &result);
    if (res != 0) {
        entry["is_reachable"] = false;
    }
    else {
        memcpy(&server.addr, result->ai_addr, result->ai_addrlen);
        server.addr_len = result->ai_addrlen;

        sockaddr_in* ipv4 = reinterpret_cast<sockaddr_in*>(result->ai_addr);

        char ip_str_buffer[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &ipv4->sin_addr, ip_str_buffer, sizeof(ip_str_buffer));
        server.ip_str = ip_str_buffer;
        server.ip_addr = ipv4->sin_addr;

        freeaddrinfo(result);

        entry["is_reachable"] = true;
        entry["ip"] = server.ip_str;
        entry["family"] = server.addr.ss_family;
        entry["expires"] = timestamp_ms() + DNS_CACHE_TTL;
    }

    dns_cache[server.host] = entry;
    write_json(dns_cache_path, dns_cache);

    return res;
}

void DNSResolver::retry_hosts(std::vector<Server>& hosts) {
    for (size_t i = 0; i < hosts.size(); i++) {
        resolve_hostname(hosts[i]);
    }
}