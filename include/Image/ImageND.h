#pragma once
#include <cstring>       // for memset, memcpy
#include <stdexcept>     // for std::out_of_range
#include <algorithm>     // for std::clamp

class ImageND {
public:
    int width;
    int height;
    int depth;   // 2Dならdepth = 1
    float* data;

    // コンストラクタ
    ImageND(int w, int h, int d = 1)
        : width(w), height(h), depth(d), data(nullptr) 
    {
        if (w <= 0 || h <= 0 || d <= 0)
            throw std::invalid_argument("Invalid image dimensions");

        data = new float[static_cast<size_t>(width) * height * depth];
        clear();
    }

    // デストラクタ
    ~ImageND() {
        delete[] data;
    }

    // コピーコンストラクタ
    ImageND(const ImageND& other)
        : width(other.width), height(other.height), depth(other.depth),
          data(new float[static_cast<size_t>(other.width) * other.height * other.depth]) 
    {
        std::memcpy(data, other.data, sizeof(float) * width * height * depth);
    }

    // コピー代入
    ImageND& operator=(const ImageND& other) {
        if (this != &other) {
            delete[] data;
            width = other.width;
            height = other.height;
            depth = other.depth;
            data = new float[static_cast<size_t>(width) * height * depth];
            std::memcpy(data, other.data, sizeof(float) * width * height * depth);
        }
        return *this;
    }

    // ムーブコンストラクタ
    ImageND(ImageND&& other) noexcept
        : width(other.width), height(other.height), depth(other.depth), data(other.data) 
    {
        other.data = nullptr;
        other.width = 0;
        other.height = 0;
        other.depth = 0;
    }

    // ムーブ代入
    ImageND& operator=(ImageND&& other) noexcept {
        if (this != &other) {
            delete[] data;
            width = other.width;
            height = other.height;
            depth = other.depth;
            data = other.data;

            other.data = nullptr;
            other.width = 0;
            other.height = 0;
            other.depth = 0;
        }
        return *this;
    }

    // 値への参照取得（境界チェックあり）
    float& at(int x, int y, int z = 0) {
        if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth)
            throw std::out_of_range("Index out of bounds");
        return data[static_cast<size_t>(z) * width * height + y * width + x];
    }

    const float& at(int x, int y, int z = 0) const {
        if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth)
            throw std::out_of_range("Index out of bounds");
        return data[static_cast<size_t>(z) * width * height + y * width + x];
    }

    // 全要素をゼロクリア
    void clear() {
        std::memset(data, 0, sizeof(float) * static_cast<size_t>(width) * height * depth);
    }

    // 総ピクセル数
    size_t size() const {
        return static_cast<size_t>(width) * height * depth;
    }
};
