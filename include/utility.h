#ifndef UTILITY_H
#define UTILITY_H

#include <iostream>
#include <string>
#include <cmath>
#include <chrono>

#ifndef M_PI
#define M_PI 3.141592653589793
#endif


#if __has_include(<filesystem>)
    #include <filesystem>
    namespace fs = std::filesystem;
#elif __has_include(<experimental/filesystem>)
    #include <experimental/filesystem>
    namespace fs = std::experimental::filesystem;
#else
    #error "No filesystem support"
#endif


struct voxel {
    int x;
    int y;
    int z;
    float value;
};
struct point {
    int id;
    float x;
    float y;
    float z;
    float value;
};

inline float Pnorm(const point& p){
    return std::sqrt(p.x*p.x + p.y*p.y + p.z*p.z);
}


inline float Pdot(const point& p1, const point& p2){
    return p1.x*p2.x + p1.y*p2.y + p1.z*p2.z;
}

inline point Pcross(const point& p1, const point& p2){
    point output;
    output.x = p1.y*p2.z - p1.z*p2.y;
    output.y = p1.z*p2.x - p1.x*p2.z;
    output.z = p1.x*p2.y - p1.y*p2.x;
    output.id = 0;
    output.value = 0.0;
    return output;
}

inline float Pangle(const point& p1, const point& p2){
    float d = Pdot(p1, p2);
    float n1 = Pnorm(p1);
    float n2 = Pnorm(p2);
    float cos_theta = d / (n1 * n2);
    // 数値誤差対策
    cos_theta = std::clamp(cos_theta, -1.0f, 1.0f);
    return std::acos(cos_theta); // ラジアン
}

inline point Padd(const point& p1, const point& p2){
    point pout = {0, p1.x + p2.x, p1.y + p2.y, p1.z + p2.z, 0.0};
    return pout;
}

inline point Psub(const point& p1, const point& p2){
    point pout = {0, p1.x - p2.x, p1.y - p2.y, p1.z - p2.z, 0.0};
    return pout;
}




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



class Timer {
public:
    using Time = std::chrono::time_point<std::chrono::high_resolution_clock>;
    using Duration = std::chrono::microseconds;

    Timer() : start_(std::chrono::high_resolution_clock::now()) {}

    Time GetTime() const {
        return std::chrono::high_resolution_clock::now();
    }

    static long long GetDurationMicroseconds(const Time& start, const Time& end) {
        return std::chrono::duration_cast<Duration>(end - start).count();
    }

    static double GetDurationSeconds(const Time& start, const Time& end) {
      return std::chrono::duration<double>(end - start).count();
    }

private:
    Time start_;
};

#endif //UTILITY_H