#ifndef UTILITY_H
#define UTILITY_H

#include <iostream>
#include <string>
#include <cmath>
#include <chrono>

#include <fstream>
#include <mutex>

#include <iomanip>
#include <sstream>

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

#ifdef DEBUG
#define IFDEBUG(code) code
#else
#define IFDEBUG(code)
#endif

#ifdef TIMER
#define IFTIMER(code) code
#else
#define IFTIMER(code)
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


#define TIME_FUNC(timer, funcCall) \
    do { \
        auto start = timer.GetTime(); \
        funcCall; \
        auto end = timer.GetTime(); \
        double duration_s = timer.GetDurationSeconds(start, end); \
        std::cout << #funcCall << " took " << duration_s << "s" << std::endl; \
    } while(0)

#define TIME_FUNC_RET(timer, retVar, funcCall) \
    do { \
        auto start = timer.GetTime(); \
        retVar = funcCall; \
        auto end = timer.GetTime(); \
        double duration_s = timer.GetDurationSeconds(start, end); \
        std::cout << #funcCall << " took " << duration_s << "s" << std::endl; \
    } while(0)



class StageLogger {
public:
    StageLogger(const std::string& filename){
        m_logfile.open(filename, std::ios::out | std::ios::trunc);
        if (!m_logfile.is_open()) {
            std::cerr << "FATAL: Could not open log file: " << filename << std::endl;
        }
        m_logfile.clear();
    } 

    ~StageLogger(){
        if (m_logfile.is_open()) {
            m_logfile.close();
        }
    }                           

    bool Log(int id, float x, float y, float z){
        if (!m_logfile.is_open()) {
            return false;
        }
        
        std::lock_guard<std::mutex> lock(m_mutex);

        auto now = std::chrono::system_clock::now();
        auto in_time_t = std::chrono::system_clock::to_time_t(now);

        std::tm timeinfo = {};
        localtime_s(&timeinfo, &in_time_t);

        std::stringstream ss;
        ss << std::put_time(&timeinfo, "%X"); // 時間のみ

        // 初回のみ日付を書き込む場合
        if (!m_date_written) {
            std::stringstream date_ss;
            date_ss << std::put_time(&timeinfo, "%Y-%m-%d");
            m_logfile << "Date," << date_ss.str() << std::endl;
            m_logfile << "Time,X,Y,Z" << std::endl;
            m_date_written = true;
        }
        m_logfile << ss.str() << "," << id << "," << x << "," << y << "," << z << std::endl;
        m_logfile.flush();
        return true;
    }

public:
    std::ofstream m_logfile;
    std::mutex m_mutex;
    bool m_date_written = false;
};

std::string GetStreamErrorString(std::ios::iostate state);



#endif //UTILITY_H