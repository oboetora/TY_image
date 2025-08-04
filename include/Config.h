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

// ヘルパー関数: コマンドライン引数、設定ファイル、デフォルト値からパラメータを取得
template <typename T>
inline T getParameter(const cxxopts::ParseResult& result, const std::unordered_map<std::string, std::string>& config, const std::string& key, T defaultValue) {
    if (result.count(key)) {
        return result[key].as<T>();
    }
    if (config.count(key)) {
        try {
            if constexpr (std::is_same_v<T, std::string>) {
                return config.at(key);
            } else {
                // 数値型の場合は変換
                if constexpr (std::is_same_v<T, int>) {
                    return std::stoi(config.at(key));
                } else {
                    return std::stof(config.at(key));
                }
            }
        } catch (const std::invalid_argument& e) {
            std::cerr << "[WARNING] Invalid value for " << key << " in config file. Using default: " << defaultValue << std::endl;
            return defaultValue;
        }
    }
    return defaultValue;
}