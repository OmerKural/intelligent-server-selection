#pragma once

#include "server_pool.h"
#include "ping_session.h"
#include "icmp_socket.h"

class PingEngine {
public:
    PingEngine(ServerPool& pool, ICMPSocket& sock);
    
    void start();

private:
    std::vector<PingSession> sessions;

    ICMPSocket& sock;
    
    void try_send(PingSession& session);
    void try_receive(PingSession& session);

    int calc_timeout();
};