#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <regex>
#include <nlohmann/json.hpp>
#include <iostream>

#include "server.h"

using json = nlohmann::json;

inline json parse_json(const std::string& path) {
    std::ifstream f(path);

    if (!f.is_open()) {
        throw std::runtime_error("Could not open file: " + path);
    }
    if (f.peek() == std::ifstream::traits_type::eof()) {
        throw std::runtime_error("File is empty: " + path);
    }

    json data = json::parse(f);
    f.close();

    return data;
}

inline void write_json(const std::string& path, json& data) {
    std::ofstream f(path);
    std::cout << data.dump(4) << std::endl;
    f << data.dump(4);
    f.close();
}