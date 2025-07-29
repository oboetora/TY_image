#ifndef UTILITY_H
#define UTILITY_H

#include <iostream>
#include <string>
struct point {
    int id;
    float x;
    float y;
    float z;
    float value;
};

struct voxel {
    int x;
    int y;
    int z;
    float value;
};


#if __has_include(<filesystem>)
    #include <filesystem>
    namespace fs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
    #include <experimental/filesystem>
    namespace fs = std::experimental::filesystem;
#else
    #error "No filesystem support"
#endif


inline bool makeDirectory(const std::string& path) {
    fs::path dirPath(path);
    if (!fs::exists(dirPath)) {
        std::cout << "[INFO] Directory does not exist. Creating: " << path << std::endl;
        try {
            return fs::create_directories(dirPath);
        } catch (const fs::filesystem_error& e) {
            std::cerr << "[ERROR] Failed to create directory: " << e.what() << std::endl;
            return false;
        }
    }
    return true;
}


#endif //UTILITY_H