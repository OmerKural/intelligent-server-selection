#pragma once

#include <netdb.h>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

#include "server_record.h"

class Server {
public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string hostname, port;

    addrinfo* ipinfo;
    std::string ip_str;

    ServerRecord record;

    float score;

    Server();
    Server(std::string hostname);

    bool is_unreachable() { return !record.is_reachable; }

    void save_record();
    void print_record(int flag);

    bool operator<(const Server& s) { return score < s.score; }

    void resolve_hostname();
private:
    float calculate_score(json& data);
};