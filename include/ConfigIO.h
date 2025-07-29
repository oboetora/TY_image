// ConfigIO.h
#pragma once

#include <fstream>
#include <sstream>
#include <unordered_map>
#include <string>
#include <iostream>

inline std::unordered_map<std::string, std::string> loadConfig(const std::string& filename) {
    std::unordered_map<std::string, std::string> config;
    std::ifstream file(filename);
    if (!file.is_open()) return config;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream is(line);
        std::string key, value;
        if (std::getline(is, key, '=') && std::getline(is, value)) {
            config[key] = value;
        }
    }
    return config;
}

inline void saveConfig(const std::string& filename, const std::unordered_map<std::string, std::string>& config) {
    std::ofstream file(filename);
    for (const auto& [key, value] : config) {
        file << key << " = " << value << "\n";
    }
}
