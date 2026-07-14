#include "server.h"
#include "utils.h"

#include <iostream>
#include <fstream>

Server::Server() : record(ServerRecord{}) {}

/*
"server_hostname" :{
    count,
    avg_rtt,
    avg_jitter,
    avg_loss, (percentage) -> biased for low packet count
    last_record, -> date & time

    maybe: all time min rtt, all time max rtt as tiebreaker
}
*/
void Server::save_record() {
    // ! do this once rather than recording each time
    json data = parse_json("data/server_history.json");

    json server_history = data[ip_str];
    if (server_history.is_null()){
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

    data[ip_str] = server_history;

    std::cout << data.dump(4) << '\n';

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