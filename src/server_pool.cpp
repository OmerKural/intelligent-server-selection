#include <iostream>

#include "server_pool.h"
#include "utils.h"

void ServerPool::load_from(const std::string& path) {
    json data = parse_json(path);
    for (const auto& item : data) {
        Server s;
        s.lat = item.at("lat").get<double>();
        s.lon = item.at("lon").get<double>();
        s.cc = item.at("cc").get<std::string>();
        s.sponsor = item.at("sponsor").get<std::string>();

        std::string host = item.at("host").get<std::string>();
        auto pos = host.find(':');
        s.host = host.substr(0, pos);

        int res = s.resolve_hostname();
        if (res != 0) {
            std::cout << "Skipping server due to hostname resolution failure: " << s.host << std::endl;
            continue;
        }
        
        s.print();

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
    json ranking = json::array();
    
    unsigned int place = 1;
    for (auto& s : pool) {
        if (s.is_unreachable()) {
            continue;
        }

        json entry = {
            {"rank", place++},
            {"lat", s.lat},
            {"lon", s.lon},
            {"host", s.host},
            {"ip", s.ip_str},
            {"cc", s.cc},
            {"sponsor", s.sponsor},
            {"score", s.score},
            {"avg_rtt_ms", s.record.avg_rtt_ms},
            {"jitter_ms", s.record.jitter_ms},
            {"loss_percentage", s.record.loss_percentage},
        };

        ranking.push_back(entry);
    }

    write_json(path, ranking);

    std::cout << "Ranking saved to " << path << '\n';
}