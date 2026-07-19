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

void ServerPool::pretty_print() {
    std::vector<Server> unreachable;

    for (size_t i = 0, j = 0; i < pool.size(); i++) {
        if (pool[i].is_unreachable()) {
            unreachable.push_back(pool[i]);
        }
        else {
            std::cout <<
                std::setw(4) << std::left << j++ << " | " <<
                std::setw(100) << std::left << pool[i].hostname <<
                std::setw(20) << std::left << pool[i].ip_str << " | score: " <<
                std::setw(10) << std::left << pool[i].score <<
                '\n';
        }
    }

    std::cout << "--------------------------------------------------\n";

    for (size_t i = 0; i < unreachable.size(); i++) {
        std::cout <<
            std::setw(4) << std::left << i << " | " <<
            std::setw(100) << std::left << pool[i].hostname <<
            std::setw(20) << std::left << pool[i].ip_str << " | score: " <<
            std::setw(10) << std::left << pool[i].score <<
            '\n';
    }

}