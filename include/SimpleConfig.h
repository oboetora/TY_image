#pragma once

#include <fstream>
#include <sstream>
#include <unordered_map>
#include <string>
#include <iostream>
#include <stdexcept>

class SimpleConfig {
public:
    SimpleConfig(const std::string& filepath = "config.ini") : filepath_(filepath) {
        load();
    }

    // 設定値を取得する。キーが存在しない場合はデフォルト値を返す。
    template <typename T>
    T get(const std::string& key, const T& defaultValue) const {
        if (config_.count(key)) {
            try {
                std::string value = config_.at(key);
                if constexpr (std::is_same_v<T, std::string>) {
                    return value;
                } else if constexpr (std::is_same_v<T, int>) {
                    return std::stoi(value);
                } else if constexpr (std::is_same_v<T, float>) {
                    return std::stof(value);
                } else if constexpr (std::is_same_v<T, double>) {
                    return std::stod(value);
                } else if constexpr (std::is_same_v<T, bool>) {
                    if (value == "true" || value == "1") {
                        return true;
                    } else if (value == "false" || value == "0") {
                        return false;
                    }
                    else {
                         std::cerr << "[WARNING] Invalid boolean value for " << key << " in config file. Using default: " << defaultValue << std::endl;
                         return defaultValue;
                    }
                }
                else {
                    throw std::runtime_error("Unsupported type for configuration value.");
                }
            } catch (const std::invalid_argument& e) {
                std::cerr << "[WARNING] Invalid value for " << key << " in config file. Using default: " << defaultValue << std::endl;
                return defaultValue;
            } catch (const std::out_of_range& e) {
                 std::cerr << "[WARNING] Value for " << key << " is out of range. Using default: " << defaultValue << std::endl;
                return defaultValue;
            }
        }
        return defaultValue;
    }

    // 設定値を設定する
    void set(const std::string& key, const std::string& value) {
        config_[key] = value;
    }

    // 設定をファイルに保存する
    void save() const {
        std::ofstream file(filepath_);
        if (file.is_open()) {
            for (const auto& [key, value] : config_) {
                file << key << " = " << value << "\n";
            }
        } else {
            std::cerr << "Error opening file for saving: " << filepath_ << std::endl;
        }
    }

private:
    void load() {
        std::ifstream file(filepath_);
        if (file.is_open()) {
            std::string line;
            while (std::getline(file, line)) {
                std::istringstream is(line);
                std::string key, value;
                if (std::getline(is, key, '=') && std::getline(is, value)) {
                    size_t first = key.find_first_not_of(' ');
                    if (std::string::npos == first)
                    {
                        key = "";
                    }
                    else {
                      size_t last = key.find_last_not_of(' ');
                      key = key.substr(first, (last - first + 1));
                    }

                    config_[key] = value;
                }
            }
        } else {
            std::cerr << "Warning: Could not open config file: " << filepath_ << std::endl;
        }
    }

private:
    std::string filepath_;
    std::unordered_map<std::string, std::string> config_;
};