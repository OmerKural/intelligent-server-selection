#include "server.h"
#include "utils.h"

#include <iostream>
#include <fstream>
#include <arpa/inet.h>

Server::Server(double lat, double lon, std::string cc, std::string sponsor, std::string host) :
    lat(lat), lon(lon), cc(cc), sponsor(sponsor), host(host),
    record(ServerRecord{}),
    score(-1),
    is_selected(false),
    is_reachable(false),
    is_tested(false) {}

void Server::push_result(const PingResult& result) {
    if (result.is_received) {
        is_reachable = true;
    }
    record.push(result);
}

double Server::get_score() const {
    if (!is_reachable) {
        return INT_MAX;
    }

    // Base score <= 1
    double base_score = (0.6 * record.avg_rtt_ms) + (0.4 * record.jitter_ms);

    // Example: 0% loss = 1.0 multiplier, 10% loss = ~1.48x penalty
    double loss_factor = 1.0 + (record.loss_pct / 10.0) * (record.loss_pct / 10.0);

    return base_score * loss_factor;
}

/*
"server_hostname" :{
    count,
    avg_rtt,
    avg_jitter,
    avg_loss, (percentage) -> biased for low packet count
    score,
    todo // last_record, -> date & time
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
        avg_loss = (avg_loss * count + record.loss_pct) / (count + 1.0);
        count += 1;
    }

    double last_score = server_history.value("score", 0.0);
    score = (last_score * count + get_score()) / (count + 1);
    server_history["score"] = score;

    server_history["count"] = count;
    server_history["avg_rtt"] = avg_rtt;
    server_history["avg_jitter"] = avg_jitter;
    server_history["avg_loss"] = avg_loss;
    server_history["is_reachable"] = is_reachable;
    server_history["timestamp"] = timestamp_datentime();


    data[ip_str] = server_history;

    write_json("data/server_records_by_country/" + cc + ".json", data);
}