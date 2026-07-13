#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <fstream>
#include <regex>
#include <nlohmann/json.hpp>

#include "server.h"

using json = nlohmann::json;

json parse_servers(const std::string& path) {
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

std::vector<Server> load_servers(const std::string& path) {
    json data = parse_servers(path);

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
            std::cout << "No port found in host address!\n";
            s.hostname = host;
            s.port = -1;
        }

        servers.push_back(s);
    }
    return servers;
}

void extract_statistics(std::array<char, 512>& buffer) {

}

#endif