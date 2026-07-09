#ifndef SERVER_H
#define SERVER_H

#include <string>

class server {
private:

public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string host;
    server() {};
    server(unsigned int id, std::string city, std::string country, std::string sponsor, std::string host) :
        id(id), city(city), country(country), sponsor(sponsor), host(host) {};
};

#endif