#ifndef SERVER_H
#define SERVER_H

#include <string>
#include "server_record.h"

class Server {
public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string hostname, port;

    addrinfo* ip;

    ServerRecord record;

    Server() {};
};

#endif