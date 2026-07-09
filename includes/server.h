#ifndef SERVER_H
#define SERVER_H

#include <string>
#include "server_performance.h"

class server {
public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string ip, port;

    server() {};
};

#endif