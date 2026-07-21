#pragma once

#include <netdb.h>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

#include "server_record.h"

class Server {
public:
    double lat, lon;
    std::string cc;
    std::string host;
    std::string sponsor;

    addrinfo* ipinfo;
    std::string ip_str;

    ServerRecord record;
    bool is_tested = false;

    double score;

    Server();
    Server(std::string host);

    bool is_unreachable() { return !record.is_reachable; }

    void save_record(const std::string& cc);

    bool operator<(const Server& s) { return score < s.score; }

    int resolve_hostname();

    void print();

private:
    double calculate_score(json& data);
};