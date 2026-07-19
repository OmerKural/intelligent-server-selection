#include "server.h"
#include "utils.h"

#include <iostream>
#include <fstream>
#include <arpa/inet.h>

/*
 Server Score =
 * (0.40 × Latency Score) | using rtt instead of latency for now
 + (0.25 × Jitter Score)
 ! + (0.20 × Congestion Score) | what is congestion?
 + (0.15 × Historical Performance Score)
 ! what about loss?
*/
float Server::calculate_score(json& data) {
    if (!data["is_reachable"]) {
        return -1.f;
    }

    float avg_rtt = data.value("avg_rtt", 0.f);
    float avg_jitter = data.value("avg_jitter", 0.f);

    float score =
        0.6 * avg_rtt +
        0.4 * avg_jitter
        ;
    return score;
}

void Server::resolve_hostname() {
    addrinfo hints{ .ai_family = AF_INET }; // * IPV4 but may also get IPV6... Must fix

    // NOTE: ICMP packets don't need ports, hence the nullptr.
    int res = getaddrinfo(hostname.c_str(), nullptr, &hints, &ipinfo);
    if (res != 0) {
        throw std::runtime_error(std::string("getaddrinfo() failed: ") + gai_strerror(res));
    }

    sockaddr_in* ipv4 = reinterpret_cast<sockaddr_in*>(ipinfo->ai_addr);
    char ip_str_buffer[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &ipv4->sin_addr, ip_str_buffer, sizeof(ip_str_buffer));
    ip_str = ip_str_buffer;
}

Server::Server() : record(ServerRecord{}), score(-1) {}
Server::Server(std::string hostname) {
    this->hostname = hostname;
    resolve_hostname();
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
void Server::save_record() {
    // ! do this once rather than recording each time
    json data = parse_json("data/server_history.json");
    if (data.is_null()) {
        data = json::object();
    }

    json server_history = data[ip_str];
    if (server_history.is_null()) {
        server_history = json::object();
    }

    float count = server_history.value("count", 0.f);
    float avg_rtt = server_history.value("avg_rtt", 0.f);
    float avg_jitter = server_history.value("avg_jitter", 0.f);
    float avg_loss = server_history.value("avg_loss", 0.f);

    server_history["count"] = count + 1.f;
    server_history["avg_rtt"] = (avg_rtt * count + record.avg_rtt_ms) / (count + 1.f);
    server_history["avg_jitter"] = (avg_jitter * count + record.jitter_ms) / (count + 1.f);
    server_history["avg_loss"] = (avg_loss * count + record.loss_percentage) / (count + 1.f);
    server_history["is_reachable"] = record.is_reachable;

    score = calculate_score(server_history);

    server_history["score"] = score;

    data[ip_str] = server_history;

    write_json("data/server_history.json", data);
}

void Server::print_record(int flag) {
    printf("--- %s ping statistics ---\n", hostname.c_str());
    printf("%u packets transmitted, %u received, %.2f%% packet loss, time %.3fms\n",
        record.sent, record.received, record.loss_percentage, record.total_rtt_ms
    );
    if (flag == 0) {
        printf("rtt min/avg/max/jitter = %.3f/%.3f/%.3f/%.3f ms\n",
            record.min_rtt_ms, record.avg_rtt_ms, record.max_rtt_ms, record.jitter_ms
        );
    }
}
