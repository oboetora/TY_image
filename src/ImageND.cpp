#include "Image/ImageND.h"
#include <cstring>       // for memset, memcpy
#include <stdexcept>     // for std::out_of_range
#include <algorithm>     // for std::clamp
#include <vector>
#include <iostream>

// コンストラクタ
ImageND::ImageND(int w, int h, int d)
    : width(w), height(h), depth(d), data(nullptr)
{
    if (w <= 0 || h <= 0 || d <= 0)
        throw std::invalid_argument("Invalid image dimensions");

    data = new float[static_cast<size_t>(width) * height * depth];
    clear();
}

// デストラクタ
ImageND::~ImageND() {
    delete[] data;
}

// コピーコンストラクタ
ImageND::ImageND(const ImageND& other)
    : width(other.width), height(other.height), depth(other.depth),
    data(new float[static_cast<size_t>(other.width) * other.height * other.depth])
{
    std::memcpy(data, other.data, sizeof(float) * width * height * depth);
}

// コピー代入
ImageND& ImageND::operator=(const ImageND& other) {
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
ImageND::ImageND(ImageND&& other) noexcept
    : width(other.width), height(other.height), depth(other.depth), data(other.data)
{
    other.data = nullptr;
    other.width = 0;
    other.height = 0;
    other.depth = 0;
}

// ムーブ代入
ImageND& ImageND::operator=(ImageND&& other) noexcept {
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
float& ImageND::at(int x, int y, int z) {
    if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth)
        throw std::out_of_range("Index out of bounds");
    return data[static_cast<size_t>(z) * width * height + y * width + x];
}

const float& ImageND::at(int x, int y, int z) const {
    if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth)
        throw std::out_of_range("Index out of bounds");
    return data[static_cast<size_t>(z) * width * height + y * width + x];
}


ImageND ImageND::crop(int x0, int y0, int z0, int cw, int ch, int cd) {
    ImageND cropped(cw, ch, cd);
    for (int z = 0; z < cd; ++z) {
        for (int y = 0; y < ch; ++y) {
            for (int x = 0; x < cw; ++x) {
                cropped.at(x, y, z) = this->at(x0 + x, y0 + y, z0 + z);
            }
        }
    }
    return cropped;
}

double ImageND::getAverage() const {
    if (data == nullptr) {
        std::cerr << "Image data is empty." << std::endl;
        return 0.0;
    }

    size_t totalSize = static_cast<size_t>(width) * height * depth;
    double sum = 0.0;

    for (size_t i = 0; i < totalSize; ++i) {
        sum += data[i];
    }

    return sum / static_cast<double>(totalSize);
}


std::vector<double> ImageND::getAverageProfile() {
    std::vector<double> result;
    result.reserve(depth);
    if (data == nullptr) {
        std::cerr << "Image data is empty." << std::endl;
        return result;
    }

    size_t sliceSize = static_cast<size_t>(width) * height;

    for (int d = 0; d < depth; ++d) {
        double sum = 0.0;
        for (size_t i = 0; i < sliceSize; ++i) {
            int index = d * sliceSize + i;
            sum += data[index];
        }
        result.push_back(sum / static_cast<double>(sliceSize));
    }

    return result;
}

// 全要素をゼロクリア
void ImageND::clear() {
    std::memset(data, 0, sizeof(float) * static_cast<size_t>(width) * height * depth);
}

// 総ピクセル数
size_t ImageND::size() const {
    return static_cast<size_t>(width) * height * depth;
}

// 複数枚画像の平均化
ImageND ImageND::getAverageImage(const std::vector<ImageND>& images) {
    if (images.empty()) {
        std::cerr << "No images provided for averaging." << std::endl;
        return ImageND(0, 0, 0); // 空の画像を返す
    }

    const int width = images[0].width;
    const int height = images[0].height;
    const int depth = images[0].depth;
    const size_t size = images[0].size();

    //結果出力用
    ImageND averageImage(width, height, depth);

    //画像のピクセル値をaverageImageに加算
    for (const auto& img : images) {
        if (img.width != width || img.height != height || img.depth != depth) {
            std::cerr << "Image dimensions do not match." << std::endl;
            return ImageND(0, 0, 0); // 空の画像を返す
        }
        for (size_t i = 0; i < size; ++i) {
            averageImage.data[i] += img.data[i];
        }
    }

    //平均化
    float invCount = 1.0f / static_cast<float>(images.size());//逆数をかける
    for(size_t i=0;i < size; ++i){
        averageImage.data[i] *= invCount;
    }

    return averageImage;
}