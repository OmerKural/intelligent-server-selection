#include <iostream>

#include "server_pool.h"
#include "utils.h"

void ServerPool::load_servers(const std::string& cc) {
    std::string server_db_path = "data/servers_by_country/" + cc + ".json";
    json server_db = parse_json(server_db_path);

    std::string dns_cache_path = "data/dns_cache_by_country/" + cc + ".json";
    json dns_cache = parse_json(dns_cache_path);

    std::vector<std::pair<std::string, int>> failed_hosts;

    int todo = server_db.size();
    int failed = 0;
    int success = 0;
    std::cout << "Loading " << todo << " servers from " << server_db_path << std::endl;
    for (const auto& item : server_db) {
        std::cout << "\rProgress: " << (success + failed) << "/" << todo
            << " (" << ((success + failed) * 100.0 / todo) << "%)"
            << " | failed = " << failed << " | success = " << success << "   "
            << std::flush;

        Server s;
        s.lat = item.at("lat").get<double>();
        s.lon = item.at("lon").get<double>();
        s.cc = item.at("cc").get<std::string>();
        s.sponsor = item.at("sponsor").get<std::string>();

        std::string host = item.at("host").get<std::string>();
        auto pos = host.find(':');
        s.host = host.substr(0, pos);

        int res = s.reconstruct_addr_from(dns_cache);
        if (res != 0) {
            failed++;
            failed_hosts.push_back({ s.host, res });
            continue;
        }
        success++;
        pool.push_back(s);
    }

    std::cout << "\rProgress: " << (success + failed) << "/" << todo
        << " (" << ((success + failed) * 100.0 / todo) << "%)"
        << " | failed = " << failed << " | success = " << success << "   "
        << std::flush << "\n";
    for (const auto& [host, res] : failed_hosts) {
        printf("getaddrinfo() failed: %s. Host: %s\n", gai_strerror(res), host.c_str());
    }
}

void ServerPool::load_history(const std::string& cc) {
    json data = parse_json("data/server_records_by_country/" + cc + ".json");
    for (Server& s : pool) {
        if (data.find(s.ip_str.c_str()) != data.end()) {
            s.is_tested = true;
            s.score = data.at(s.ip_str.c_str()).value("score", -1.0);
        }
        else {
            s.is_tested = false;
            s.score = -1.0;
        }
    }
}

void ServerPool::save_cache(const std::string& cc) {
    constexpr long DNS_CACHE_TTL = 7 * 24 * 3600; // 1 week

    std::string path = "data/dns_cache_by_country/" + cc + ".json";

    json cache = parse_json(path);

    for (const Server& s : pool) {
        json entry = {
            {"ip", s.ip_str},
            {"family", s.addr.ss_family},
            {"expires", timestamp_ms() + DNS_CACHE_TTL}
        };

        cache[s.host] = entry;
    }
    
    write_json(path, cache);
}

void ServerPool::save_ranking_output(const std::string& path) const {
    json ranking = json::array();

    unsigned int place = 1;
    for (const Server& s : pool) {
        if (!s.is_reachable) {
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

Server& ServerPool::get(const uint32_t ipaddr) {
    for (Server& s : pool) {
        if (s.get_ipaddr() == ipaddr) {
            return s;
        }
    }

    throw std::runtime_error(std::string("No server with ip address %u found.", ipaddr));
}
