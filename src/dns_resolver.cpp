#include "dns_resolver.h"
#include "server.h"
#include "utils.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <format>

DNSResolver::DNSResolver(const std::string& cc) :
    dns_cache_path(CACHE_DIR + cc + ".jsonl"),
    cc(cc) {
    load_cache();
}

int DNSResolver::resolve(Server& server, bool retry_unreachable) {
    return reconstruct_from_cache(server, retry_unreachable);
}

/*
@return 0 success, -1 hostname not found in cache, -2 cached ip invalid, -3 cache expired
*/
int DNSResolver::reconstruct_from_cache(Server& server, bool retry_unreachable) {
    if (dns_cache.find(server.host) == dns_cache.end()) {
        return resolve_hostname(server);
    }

    json entry = dns_cache[server.host];

    if (!entry["is_reachable"]) {
        if (retry_unreachable) {
            return resolve_hostname(server);
        }
        else {
            return 0;
        }
    }

    if (timestamp_ms() > entry["expires"]) {
        std::string prompt = std::format("\nCACHE: {} cache expired. Update? [y/n]: ", server.host);
        char ans = tolower(prompt_get(prompt, "yn"));
        if (ans == 'y') {
            return resolve_hostname(server);
        }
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

    // NOTE: ICMP packets don't need ports, hence the nullptr.
    int res = getaddrinfo(server.host.c_str(), nullptr, &hints, &result);
    if (res != 0) {
        json entry = {
            {"host", server.host},
            {"is_reachable", false}
        };
        write_line(entry);
        return res;
    }

    memcpy(&server.addr, result->ai_addr, result->ai_addrlen);
    server.addr_len = result->ai_addrlen;

    sockaddr_in* ipv4 = reinterpret_cast<sockaddr_in*>(result->ai_addr);

    char ip_str_buffer[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ipv4->sin_addr, ip_str_buffer, sizeof(ip_str_buffer));
    server.ip_str = ip_str_buffer;

    server.ip_addr = ipv4->sin_addr;

    freeaddrinfo(result);

    json entry = {
            {"host", server.host},
            {"ip", server.ip_str},
            {"family", server.addr.ss_family},
            {"expires", timestamp_ms() + DNS_CACHE_TTL},
            {"is_reachable", true}
    };

    write_line(entry);

    return 0;
}

void DNSResolver::load_cache() {
    std::ifstream f(dns_cache_path);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty()) {
            continue;
        }
        json entry = json::parse(line);
        std::string hostname = entry["host"];
        dns_cache[hostname] = entry;
    }
    f.close();
}

void DNSResolver::write_line(const json& entry) {
    std::ofstream f(dns_cache_path, std::ios::app);
    f << entry.dump() << '\n';
    f.close();
}