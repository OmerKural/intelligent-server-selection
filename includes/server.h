#pragma once

#include <netdb.h>
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

#include "server_record.h"

class Server {
public:
    double score;
    double lat, lon;

    ServerRecord record;

    std::string cc;
    std::string host;
    std::string sponsor;
    
    bool is_reachable;
    bool is_tested;

    addrinfo* ipinfo;
    std::string ip_str;
    in_addr ip_addr;
    
    Server();
    Server(std::string host); // for testing
    
    void calculate_record(const std::vector<PingResult>& results);
    void save_record(const std::string& cc);
    int resolve_hostname();

    bool operator<(const Server& s) { return score < s.score; }
    void print();

    uint32_t get_ipaddr() const { return ip_addr.s_addr; }
    
private:
    double calculate_score(json& data);
};