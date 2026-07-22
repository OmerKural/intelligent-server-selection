#pragma once

#include <iostream>
#include <vector>
#include <iomanip>

#include "ping_result.h"
#include "server_record.h"
#include "server.h"
#include "server_pool.h"

namespace printer {
    void print_statistics(int is_reachable, ServerRecord& record, float elapsed);
    void print_ping_results(const Server& server, const std::vector<PingResult>& results);
    void print_ranking(ServerPool &pool);
    void print_ping_results(const std::vector<PingResult>& results);
};