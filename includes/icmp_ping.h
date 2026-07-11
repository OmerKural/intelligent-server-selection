#ifndef ICMP_PING_H
#define ICMP_PING_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <iostream>
#include <cstdio>
#include <chrono>

#include "server.h"

class ICMPPing {
private:
    int raw_socket;
    icmphdr hdr;
    uint16_t id;
    uint16_t sequence;

    std::chrono::steady_clock::time_point send_time;
    std::chrono::steady_clock::time_point recv_time;

    unsigned int rtt_ms;

    /* Copy pasted. */
    uint16_t calculate_checksum(void* data, int len) {
        uint16_t* buf = static_cast<uint16_t*>(data);
        uint32_t sum = 0;

        for (; len > 1; len -= 2)
            sum += *buf++;

        if (len == 1)
            sum += *reinterpret_cast<uint8_t*>(buf);

        sum = (sum >> 16) + (sum & 0xFFFF);
        sum += (sum >> 16);
        return static_cast<uint16_t>(~sum);
    }

    void init_socket() {
        raw_socket = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
        if (raw_socket == -1) perror("socket");
        else {
            std::cout << "Raw socket for ICMP ping created successfully." << std::endl;

            timeval timeout;
            timeout.tv_sec = 1, timeout.tv_usec = 0;
            setsockopt(raw_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        }
    }

    void init_hdr() {
        id = getpid() & 0xFFFF;
        sequence = 1;

        hdr.type = ICMP_ECHO;
        hdr.code = 0;
        hdr.checksum = 0;
        hdr.un.echo.id = id;
        hdr.un.echo.sequence = sequence;
        hdr.checksum = calculate_checksum(&hdr, sizeof(hdr));
    }

    void send_request(Server &server) {
        addrinfo hints{};
        addrinfo* ip_address;
        sockaddr_in socket_addr;
        // NOTE: ICMP packets don't need ports, hence the nullptr.
        int send_packet;
        if (getaddrinfo(server.url.c_str(), nullptr, &hints, &ip_address) == 0) {
            send_time = std::chrono::steady_clock::now();
            send_packet = sendto(raw_socket, &hdr, sizeof(hdr), 0, ip_address->ai_addr, ip_address->ai_addrlen);
            if (send_packet == -1) perror("sendto");
            else std::cout << send_packet * 8 << " bits sent.\n";
        }
        else perror("getaddrinfo");
        freeaddrinfo(ip_address);
    }

    void receive_reply() {
        char buffer[1024]; // ip header
        sockaddr server_addr{};
        socklen_t server_addr_len = sizeof(server_addr);

        ssize_t message_len = recvfrom(raw_socket, &buffer, sizeof(buffer), 0, &server_addr, &server_addr_len);
        recv_time = std::chrono::steady_clock::now();

        rtt_ms = std::chrono::duration_cast<std::chrono::milliseconds>(recv_time - send_time).count();

        if (message_len == -1) perror("recvfrom");
        else {
            ip* ip_header = reinterpret_cast<ip*>(buffer);
            unsigned int offset = ip_header->ip_hl * 4;
            icmphdr hdr = *reinterpret_cast<icmphdr*>(buffer + offset);

            if (hdr.un.echo.id == id && hdr.un.echo.sequence == sequence) {
                std::cout << "Correct id and sequence.\n";
                if (hdr.type == 0 && hdr.code == 0) {
                    std::cout << "Correct type and code.\n";
                    std::cout << "Received ping reply successfully.\n";
                }
                else {
                    std::cout <<
                        "Not an ICMP ping reply.\n" <<
                        "type : " << hdr.type << "\n" <<
                        "code : " << hdr.code << "\n";
                }
            }
            else {
                std::cout <<
                    "Sequence and/or id incorrect.\n" <<
                    "sequence: " << hdr.un.echo.sequence << "\n" <<
                    "id : " << hdr.un.echo.id << "\n";
            }

            std::cout << message_len << " bytes received.\n";
        }
    }

public:
    void init() {
        this->init_socket();
        this->init_hdr();
    }

    unsigned int ping(Server& server) {
        send_request(server);
        receive_reply();
        return rtt_ms;
    }
};

#endif