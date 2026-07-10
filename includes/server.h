#ifndef SERVER_H
#define SERVER_H

#include <string>
#include "server_performance.h"

class Server {
public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string ip, port;

    ServerPerformance performance;

    Server() {};
};

#endif