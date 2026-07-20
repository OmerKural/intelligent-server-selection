#pragma once

#include <iostream>
#include <vector>
#include <iomanip>

#include "ping_result.h"
#include "server_record.h"
#include "server.h"

namespace printer {
    void print_record(int is_reachable, ServerRecord& record);
    void print_ping_results(const Server& server, const std::vector<PingResult>& results);
};