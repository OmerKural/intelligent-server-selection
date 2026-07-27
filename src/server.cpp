#include "server.h"
#include "utils.h"

#include <iostream>
#include <fstream>
#include <arpa/inet.h>

Server::Server() : record(ServerRecord{}), score(-1) {}
Server::Server(std::string host) {
    this->host = host;
    resolve_hostname();
}

/*
 Server Score =
 * (0.40 × Latency Score) | using rtt instead of latency for now
 + (0.25 × Jitter Score)
 ! + (0.20 × Congestion Score) | what is congestion?
 + (0.15 × Historical Performance Score)
 ! what about loss?
*/
double Server::calculate_score(json& data) {
    if (!data["is_reachable"]) {
        return -1.0;
    }

    double avg_rtt = data.value("avg_rtt", 0.0);
    double avg_jitter = data.value("avg_jitter", 0.0);

    double score =
        0.6 * avg_rtt +
        0.4 * avg_jitter
        ;
    return score;
}

int Server::reconstruct_addr_from(const json& data) {
    if (data.find(host) == data.end()) {
        return resolve_hostname();
    }

    json entry = data[host];

    if (timestamp_ms() > entry["expires"]) {
        std::string prompt = std::format("\nCACHE: {} cache expired. Update? [y/n]: ", host);
        char ans = tolower(prompt_get(prompt, "yn"));
        if (ans == 'y') {
            return resolve_hostname();
        }
    }

    int cached_family = entry["family"];
    std::string cached_ip_str = entry["ip"];
    
    sockaddr_in addr_buff{};
    addr_buff.sin_family = cached_family;
    
    if (inet_pton(cached_family, cached_ip_str.c_str(), &addr_buff.sin_addr) != 1) {
        throw std::runtime_error("Invalid cached IP: " + ip_str);
    }
    
    memcpy(&addr, &addr_buff, sizeof(addr_buff));

    addr_len = sizeof(addr_buff);
    ip_addr = addr_buff.sin_addr;
    ip_str = cached_ip_str;

    return 0;
}

int Server::resolve_hostname() {
    addrinfo* result;

    addrinfo hints{ .ai_family = AF_INET };
    // NOTE: ICMP packets don't need ports, hence the nullptr.
    int res = getaddrinfo(host.c_str(), nullptr, &hints, &result);
    if (res != 0) {
        return res;
    }

    memcpy(&addr, result->ai_addr, result->ai_addrlen);
    addr_len = result->ai_addrlen;

    sockaddr_in* ipv4 = reinterpret_cast<sockaddr_in*>(result->ai_addr);

    char ip_str_buffer[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ipv4->sin_addr, ip_str_buffer, sizeof(ip_str_buffer));
    ip_str = ip_str_buffer;

    ip_addr = ipv4->sin_addr;

    freeaddrinfo(result);

    return 0;
}

void Server::calculate_record(const std::vector<PingResult>& results) {
    record.calculate(results);
    if (record.get_received() == 0) {
        is_reachable = false;
    }
    else {
        is_reachable = true;
    }
}

/*
"server_hostname" :{
    count,
    avg_rtt,
    avg_jitter,
    ? avg_loss, (percentage) -> biased for low packet count
    score,
    todo // last_record, -> date & time

    ? maybe: all time min rtt, all time max rtt as tiebreaker
}
*/
void Server::save_record(const std::string& cc) {
    // ! do this once rather than recording each time
    json data = parse_json("data/server_records_by_country/" + cc + ".json");
    if (data.is_null()) {
        data = json::object();
    }

    json server_history = data[ip_str];
    if (server_history.is_null()) {
        server_history = json::object();
    }

    unsigned int count = server_history.value("count", 0);
    double avg_rtt = server_history.value("avg_rtt", 0.0);
    double avg_jitter = server_history.value("avg_jitter", 0.0);
    double avg_loss = server_history.value("avg_loss", 0.0);

    if (is_reachable) {
        avg_rtt = (avg_rtt * count + record.avg_rtt_ms) / (count + 1.0);
        avg_jitter = (avg_jitter * count + record.jitter_ms) / (count + 1.0);
        avg_loss = (avg_loss * count + record.loss_percentage) / (count + 1.0);
        count += 1;
    }

    server_history["count"] = count;
    server_history["avg_rtt"] = avg_rtt;
    server_history["avg_jitter"] = avg_jitter;
    server_history["avg_loss"] = avg_loss;
    server_history["is_reachable"] = is_reachable;

    score = calculate_score(server_history);

    server_history["score"] = score;

    data[ip_str] = server_history;

    write_json("data/server_records_by_country/" + cc + ".json", data);
}