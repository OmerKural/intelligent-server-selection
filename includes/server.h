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
    
    std::string cc;
    std::string sponsor;
    std::string host;
    
    bool is_selected;
    bool is_reachable;
    bool is_tested;

    ServerRecord record;
    sockaddr_storage addr;
    socklen_t addr_len;
    std::string ip_str;
    
    Server(double lat, double lon, std::string cc, std::string sponsor, std::string host);
    
    void push_result(const PingResult& result);
    void save_record(const std::string& cc);
    
    bool operator<(const Server& s) { return score < s.score; }
    
    uint32_t get_ipaddr() const { return ip_addr.s_addr; }
    double get_score() const;

    in_addr ip_addr;
};