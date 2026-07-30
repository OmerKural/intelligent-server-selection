#pragma once

#include <iostream>
#include <vector>
#include <iomanip>
#include <string>
#include <fstream>
#include <format>

#include "server_record.h"
#include "server.h"
#include "server_pool.h"

namespace printer {
    void print_statistics(const Server& server);
    void print_ping_results(const Server& server, const std::vector<PingResult>& results);
    void print_ranking(const ServerPool& pool);
};

namespace logger {
    static std::ofstream log_file("output/log.txt", std::ios::app);

    template<typename... Args>
    void log(std::format_string<Args...> fmt, Args&&... args) {
        auto message = std::format(fmt, std::forward<Args>(args)...);
        log_file << message;
        log_file.flush();
    }

    void clear_log();
};
