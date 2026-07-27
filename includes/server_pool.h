#pragma once

#include <vector>
#include <string>

#include "server.h"

class ServerPool {
public:
    void load_servers(const std::string& cc);
    void load_history(const std::string& cc);
    void save_cache(const std::string& cc);

    auto begin() { return pool.begin(); }
    auto end() { return pool.end();}
    auto begin() const { return pool.begin(); }
    auto end() const { return pool.end(); }
    
    void rank() { std::sort(pool.begin(), pool.end()); }
    void save_ranking_output(const std::string& path) const;
        
    size_t size() const { return pool.size(); }

    Server& get(const uint32_t ipaddr);
    Server& operator[] (size_t i) { return pool[i]; }
    const Server& at(size_t i) const { return pool[i]; }

private:
    std::vector<Server> pool;
};