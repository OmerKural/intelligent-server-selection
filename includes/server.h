#ifndef SERVER_H
#define SERVER_H

#include <string>

class server {
private:

public:
    unsigned int id;
    std::string city, country, sponsor;
    std::string ip, port;
    
    server() {};
};

#endif