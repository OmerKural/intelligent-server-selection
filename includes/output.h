#pragma once

#include <iostream>
#include <vector>
#include <iomanip>
#include <string>
#include <fstream>

#include "server_record.h"
#include "server.h"
#include "server_pool.h"

namespace printer {
    void print_statistics(const bool is_reachable, const ServerRecord& record);
    void print_ping_results(const Server& server, const std::vector<PingResult>& results);
    void print_ranking(const ServerPool& pool);
};

namespace logger {
    static std::ofstream log_file("output/log.txt", std::ios::app);

    void log(const std::string& row);
    void clear_log();
};
