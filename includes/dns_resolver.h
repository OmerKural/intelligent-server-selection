#pragma once

#include <string>
#include <fstream>

#include "server.h"

#define CACHE_DIR "data/dns_cache_by_country/"
#define DNS_CACHE_TTL 604800 // 1 week


class DNSResolver {
public:
    DNSResolver(const std::string& path);

    int resolve(Server& server);

private:
    json dns_cache;
    const std::string cc;
    const std::string dns_cache_path;

    int reconstruct_from_cache(Server& server);
    int resolve_hostname(Server& server);
    void load_cache();
    void write_line(const json& entry);
};