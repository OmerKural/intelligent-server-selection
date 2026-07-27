#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <regex>
#include <nlohmann/json.hpp>
#include <iostream>
#include <chrono>

#include "server.h"

using json = nlohmann::json;

inline json parse_json(const std::string& path) {
    if (!std::filesystem::exists(path) || std::filesystem::is_empty(path)) {
        std::ofstream f(path);
        f << "{}";
        f.close();
    }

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

inline void write_json(const std::string& path, const json& data) {
    std::ofstream f(path);
    f << data.dump(4);
    f.close();
}

inline long long timestamp_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

inline char prompt_get(const std::string& prompt, const std::string& allowed) {
    while (true) {
        std::cout << prompt;
        char in;
        std::cin >> in;
        for (const char& c : allowed) {
            if (in == c) {
                return c;
            }
        }
        std::cout << "Please enter [" << allowed << "]: ";
    }
    return -1;
}