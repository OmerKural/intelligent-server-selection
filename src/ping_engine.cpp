#include "ping_engine.h"

PingEngine::PingEngine(ServerPool& pool) {
    for (Server& server : pool) {
        sessions.push_back(PingSession(server));
    }
}

void PingEngine::start() {
    bool all_done = false;
    while (!all_done) {
        for (PingSession& session : sessions) {
            try_send(session);
        }
        // poll ve ping_session ile eşleştir
    }
}