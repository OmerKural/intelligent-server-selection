#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <fstream>
#include <regex>
#include <nlohmann/json.hpp>

#include "server.h"

using json = nlohmann::json;

inline json parse_json(const std::string& path) {
    std::ifstream f(path);

    if (!f.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }
    if (f.peek() == std::ifstream::traits_type::eof()) {
        throw std::runtime_error("File is empty: " + path);
    }

    json data = json::parse(f);
    f.close();

    return data;
}

inline void write_json(const std::string& path, json &data) {
    std::ofstream f(path);
    f << data.dump(4);
    f.close();
}

inline std::vector<Server> load_servers(const std::string& path) {
    json data = parse_json(path);

    std::vector<Server> servers;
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

        servers.push_back(s);
    }
    return servers;
}

#endif