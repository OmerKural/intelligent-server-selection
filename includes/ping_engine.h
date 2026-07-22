#pragma once

#include "server_pool.h"
#include "ping_session.h"

class PingEngine {
public:
    PingEngine(ServerPool& pool);
    
    void start();

private:
    std::vector<PingSession> sessions;
    
    void try_send(PingSession& session);
    void try_receive(PingSession& session);
};