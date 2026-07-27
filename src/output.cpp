#include "output.h"

void printer::print_ping_results(const Server& server, const std::vector<PingResult>& results) {
    std::cout << "\nPING " << server.host << " (" << server.ip_str << ")\n";

    if (!server.is_reachable) {
        std::cout << "╭─────────────────────────╮\n";
        std::cout << "│ Server unreachable.     │\n";
        std::cout << "╰─────────────────────────╯\n";
        return;
    }

    std::cout << "╭──────┬──────────┬─────┬───────┬────────────╮\n";
    std::cout << "│ Seq  │ Status   │ TTL │ Bytes │ RTT (ms)   │\n";
    std::cout << "├──────┼──────────┼─────┼───────┼────────────┤\n";

    for (const auto& r : results) {
        if (r.is_received) {
            std::cout << "│ "
                << std::setw(4) << r.seq << " │ "
                << std::left << std::setw(8) << "Reply"
                << std::right << " │ "
                << std::setw(3) << static_cast<int>(r.ttl) << " │ "
                << std::setw(5) << r.bytes << " │ "
                << std::setw(10)
                << std::fixed << std::setprecision(3)
                << r.rtt_us / 1000.0
                << " │\n";
        }
        else {
            std::cout <<
                "│  --  │ Timeout  │  -  │   -   │      -     │\n";
        }
    }

    std::cout << "╰──────┴──────────┴─────┴───────┴────────────╯\n";
}

void printer::print_statistics(const Server& server) {
    printf("%u packets transmitted, %u received, %.2f%% packet loss\n",
        server.record.sent, server.record.get_received(), server.record.loss_percentage
    );
    if (server.is_reachable) {
        printf("rtt min/avg/max/jitter = %.3f/%.3f/%.3f/%.3f ms\n",
            server.record.min_rtt_ms, server.record.avg_rtt_ms, server.record.max_rtt_ms, server.record.jitter_ms
        );
    }
}

void printer::print_ranking(const ServerPool& pool) {
    std::vector<Server> unreachable;

    for (size_t i = 0, j = 0; i < pool.size(); i++) {
        if (!pool.at(i).is_reachable) {
            unreachable.push_back(pool.at(i));
        }
        else {
            std::cout << std::setprecision(2) <<
                std::setw(4) << std::left << j++ << " | " <<
                std::setw(70) << std::left << pool.at(i).host <<
                std::setw(20) << std::left << pool.at(i).ip_str << " | score=" <<
                std::setw(10) << std::left << pool.at(i).score << " | loss=" <<
                std::setw(10) << std::left << pool.at(i).record.loss_percentage <<
                '\n';
        }
    }

    std::cout << "--------------------------------------------------\n";
    std::cout << "Unreachable servers:\n";

    for (size_t i = 0; i < unreachable.size(); i++) {
        std::cout <<
            std::setw(4) << std::left << i << " | " <<
            std::setw(70) << std::left << pool.at(i).host <<
            std::setw(20) << std::left << pool.at(i).ip_str <<
            '\n';
    }
}

void logger::log(const std::string& row) {
    log_file << row;
    log_file.flush(); 
}

void logger::clear_log() {
    std::ofstream file("output/log.txt", std::ios::trunc);

    if (!file) {
        throw std::runtime_error("Failed to clear log file");
    }
}