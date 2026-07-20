#include "printer.h"

void printer::print_ping_results(const Server& server, const std::vector<PingResult>& results) {
    std::cout << "\nPING " << server.hostname << " (" << server.ip_str << ")\n";

    if (!server.record.is_reachable) {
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
                << " │  - │   -  │      -     │\n";
        }
    }

    std::cout << "╰──────┴──────────┴─────┴───────┴────────────╯\n";
}

void printer::print_record(int is_reachable, ServerRecord& record) {
    printf("%u packets transmitted, %u received, %.2f%% packet loss, time %.3fms\n",
        record.sent, record.received, record.loss_percentage, record.total_rtt_ms
    );
    if (is_reachable) {
        printf("rtt min/avg/max/jitter = %.3f/%.3f/%.3f/%.3f ms\n",
            record.min_rtt_ms, record.avg_rtt_ms, record.max_rtt_ms, record.jitter_ms
        );
    }
}