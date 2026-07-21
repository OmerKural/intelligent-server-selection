#include <iostream>

#include "server_pool.h"
#include "utils.h"

void ServerPool::load_from(const std::string& path) {
    json data = parse_json(path);
    for (const auto& item : data) {
        Server s;
        s.id = item.at("id").get<unsigned int>();
        s.city = item.at("city").get<std::string>();
        s.country = item.at("country").get<std::string>();
        s.sponsor = item.at("sponsor").get<std::string>();

        std::string host = item.at("host").get<std::string>();
        auto pos = host.find(':');
        if (pos != std::string::npos) {
            s.hostname = host.substr(0, pos);
            s.port = host.substr(pos + 1, host.size() - pos - 1);
        }
        else {
            s.hostname = host;
            s.port = -1;
            printf("No port found in host address %s\n", s.hostname.c_str());
        }

        s.resolve_hostname();

        pool.push_back(s);
    }
}

void ServerPool::load_history() {
    json data = parse_json("data/server_history.json");
    for (Server& s : pool) {
        if (data.find(s.ip_str.c_str()) != data.end()) {
            s.is_tested = true;
            s.record.is_reachable = data.at(s.ip_str.c_str()).value("is_reachable", false);
            s.score = data.at(s.ip_str.c_str()).value("score", -1);
        }
    }
}

void ServerPool::save_ranking(const std::string& path) {
    if (!std::is_sorted(pool.begin(), pool.end())) {
        rank();
    }

    json ranking = json::array();
    
    unsigned int place = 1;
    for (auto& s : pool) {
        if (s.is_unreachable()) {
            continue;
        }

        json entry = {
            {"rank", place++},
            {"id", s.id},
            {"hostname", s.hostname},
            {"ip", s.ip_str},
            {"city", s.city},
            {"country", s.country},
            {"sponsor", s.sponsor},
            {"score", s.score},
            {"avg_rtt_ms", s.record.avg_rtt_ms},
            {"jitter_ms", s.record.jitter_ms},
            {"loss_percentage", s.record.loss_percentage},
        };

        ranking.push_back(entry);
    }

    write_json(path, ranking);
}