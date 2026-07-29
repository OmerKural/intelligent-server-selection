#pragma once

#include <string>
#include <fstream>

#include "server.h"

#define CACHE_DIR "data/dns_cache_by_country/"
#define DNS_CACHE_TTL 604800000 // 1 week in ms


class DNSResolver {
public:
    DNSResolver(const std::string& path);

    int resolve(Server& server);
    
    std::vector<Server> move_unreachable() const { return std::move(unreachable); }
    std::vector<Server> move_expired() const { return std::move(expired); }

    void retry_hosts(std::vector<Server>& hosts);

private:
    json dns_cache;
    const std::string cc;
    const std::string dns_cache_path;

    std::vector<Server> unreachable;
    std::vector<Server> expired;
    
    int resolve_hostname(Server& server);
};