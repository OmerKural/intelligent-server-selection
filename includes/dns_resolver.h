#pragma once

#include <string>
#include <fstream>

#include "server.h"

#define CACHE_DIR "data/dns_cache_by_country/"
#define DNS_CACHE_TTL 604800000 // 1 week in ms


class DNSResolver {
public:
    DNSResolver(const std::string& path);

    int resolve(Server& server, bool retry_unreachable);

private:
    json dns_cache;
    const std::string cc;
    const std::string dns_cache_path;

    int reconstruct_from_cache(Server& server, bool retry_unreachable);
    int resolve_hostname(Server& server);
    void load_cache();
    void write_line(const json& entry);
};