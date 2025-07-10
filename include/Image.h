#pragma once
#include <cstring>   // for memset
#include <stdexcept>

// develop branch
class Image {
public:
    int width;
    int height;
    float* data;

    Image(int w, int h)
        : width(w), height(h), data(nullptr) {
        data = new float[width * height];
        clear();
    }

    ~Image() {
        delete[] data;
    }

    // コピーコンストラクタ
    Image(const Image& other)
        : width(other.width), height(other.height), data(new float[other.width * other.height]) {
        std::memcpy(data, other.data, sizeof(float) * width * height);
    }

    // 代入演算子
    Image& operator=(const Image& other) {
        if (this != &other) {
            delete[] data;
            width = other.width;
            height = other.height;
            data = new float[width * height];
            std::memcpy(data, other.data, sizeof(float) * width * height);
        }
        return *this;
    }

    // moveコンストラクタ
    Image(Image&& other) noexcept
        : width(other.width), height(other.height), data(other.data) {
        other.data = nullptr;
        other.width = 0;
        other.height = 0;
    }

    // move代入
    Image& operator=(Image&& other) noexcept {
        if (this != &other) {
            delete[] data;
            width = other.width;
            height = other.height;
            data = other.data;
            other.data = nullptr;
            other.width = 0;
            other.height = 0;
        }
        return *this;
    }

    float& at(int x, int y) {
        if (x < 0 || x >= width || y < 0 || y >= height)
            throw std::out_of_range("Index out of bounds");
        return data[y * width + x];
    }

    const float& at(int x, int y) const {
        if (x < 0 || x >= width || y < 0 || y >= height)
            throw std::out_of_range("Index out of bounds");
        return data[y * width + x];
    }

    void clear() {
        std::memset(data, 0, sizeof(float) * width * height);
    }
};
