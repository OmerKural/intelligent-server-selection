#include "printer.h"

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
        std::cout << "│ "
            << std::setw(4) << r.seq << " │ ";

        if (r.is_received) {
            std::cout << std::left << std::setw(8) << "Reply"
                << std::right << " │ "
                << std::setw(3) << r.ttl << " │ "
                << std::setw(5) << r.bytes << " │ "
                << std::setw(10)
                << std::fixed << std::setprecision(3)
                << r.rtt_us / 1000.0
                << " │\n";
        }
        else {
            std::cout << std::left << std::setw(8) << "Timeout"
                << std::right
                <<                " │  -  │   -   │      -     │\n";
        }
    }

    std::cout << "╰──────┴──────────┴─────┴───────┴────────────╯\n";
}

void printer::print_statistics(int is_reachable, ServerRecord& record, float elapsed) {
    printf("%u packets transmitted, %u received, %.2f%% packet loss, time %.3fms\n",
        record.sent, record.get_total_received(), record.loss_percentage, elapsed
    );
    if (is_reachable) {
        printf("rtt min/avg/max/jitter = %.3f/%.3f/%.3f/%.3f ms\n",
            record.min_rtt_ms, record.avg_rtt_ms, record.max_rtt_ms, record.jitter_ms
        );
    }
}


void printer::print_ranking(ServerPool& pool) {
    std::vector<Server> unreachable;

    for (size_t i = 0, j = 0; i < pool.size(); i++) {
        if (!pool[i].is_reachable) {
            unreachable.push_back(pool[i]);
        }
        else {
            std::cout <<
                std::setw(4) << std::left << j++ << " | " <<
                std::setw(100) << std::left << pool[i].host <<
                std::setw(20) << std::left << pool[i].ip_str << " | score: " <<
                std::setw(10) << std::left << pool[i].score <<
                '\n';
        }
    }

    std::cout << "--------------------------------------------------\n";
    std::cout << "Unreachable servers:\n";

    for (size_t i = 0; i < unreachable.size(); i++) {
        std::cout <<
            std::setw(4) << std::left << i << " | " <<
            std::setw(100) << std::left << pool[i].host <<
            std::setw(20) << std::left << pool[i].ip_str <<
            '\n';
    }
}

void printer::print_ping_results(const std::vector<PingResult>& results)
{
    std::cout << "\n"
              << "┌─────┬──────────┬───────┬─────┬─────────┐\n"
              << "│ Seq │ Status   │ Bytes │ TTL │ RTT     │\n"
              << "├─────┼──────────┼───────┼─────┼─────────┤\n";

    for (const auto& r : results) {
        std::cout << "│ "
                  << std::setw(3) << r.seq << " │ "
                  << std::setw(8) << (r.is_received ? "OK" : "LOST") << " │ "
                  << std::setw(5) << (r.bytes == -1 ? 0 : r.bytes) << " │ "
                  << std::setw(3) << (r.ttl == -1 ? 0 : r.ttl) << " │ ";

        if (r.rtt_us >= 0)
            std::cout << std::setw(5) << r.rtt_us / 1000.0 << " ms";
        else
            std::cout << std::setw(8) << "-";

        std::cout << " │\n";
    }

    std::cout << "└─────┴──────────┴───────┴─────┴─────────┘\n";
}