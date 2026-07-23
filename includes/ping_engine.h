#pragma once

#include "server_pool.h"
#include "ping_session.h"
#include "icmp_socket.h"

class PingEngine {
public:
    PingEngine(ServerPool& pool, ICMPSocket& sock);
    
    void run();
    std::vector<PingSession> move_sessions() const { return std::move(sessions); }

private:
    std::vector<PingSession> sessions;

    ICMPSocket& sock;
    
    void try_send();
    void try_receive();

    bool all_sessions_done();

    int calc_timeout();
    void expire_timeouts();
};