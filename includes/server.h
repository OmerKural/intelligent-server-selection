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
    
    bool is_reachable;
    ServerRecord record;
    bool is_tested = false;
    double score;

    addrinfo* ipinfo;
    std::string ip_str;
    in_addr ip_addr;

    Server();
    Server(std::string host);

    void save_record(const std::string& cc);

    bool operator<(const Server& s) { return score < s.score; }

    int resolve_hostname();

    void print();

private:
    double calculate_score(json& data);
};