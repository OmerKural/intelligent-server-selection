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

        pool.push_back(s);
    }
}