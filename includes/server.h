#ifndef SERVER_H
#define SERVER_H

#include <netdb.h>
#include <string>
#include "server_record.h"

class Server {
public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string hostname, port;

    addrinfo* ipinfo;
    std::string ip_str;

    ServerRecord record;

    Server();

    void save_record();
    void print_record(int flag);
};

#endif