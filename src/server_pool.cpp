#include <iostream>

#include "server_pool.h"
#include "utils.h"
#include "dns_resolver.h"

void ServerPool::load_servers(const std::string& cc) {
    std::string server_db_path = "data/servers_by_country/" + cc + ".json";
    json server_db = parse_json(server_db_path);

    DNSResolver dns(cc);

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


        std::string host = item.at("host").get<std::string>();
        auto pos = host.find(':');
        Server s(
            item.at("lat").get<double>(),
            item.at("lon").get<double>(),
            item.at("cc").get<std::string>(),
            item.at("sponsor").get<std::string>(),
            host.substr(0, pos)
        );

        int res = dns.resolve(s);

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

    std::vector<Server> unreachable = dns.move_unreachable();
    std::vector<Server> expired = dns.move_expired();

    if (unreachable.size() > 0) {
        std::string prompt = std::format("{} servers unreachable from before, retry now? [y/n]: ", unreachable.size());
        char ans = prompt_get(prompt, "yn");
        if (ans == 'y') {
            dns.retry_hosts(unreachable);
        }
    }
    if (expired.size() > 0) {
        std::string prompt = std::format("{} servers expired in cache, update now? [y/n]: ", expired.size());
        char ans = prompt_get(prompt, "yn");
        if (ans == 'y') {
            dns.retry_hosts(unreachable);
        }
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
            {"loss_pct", s.record.loss_pct},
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
