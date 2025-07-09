#pragma once
#include "Image.h"
#include <vector>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <fstream>

enum class InputBitDepth {
    Bit8,
    Bit10,
    Float
};

inline Image loadImage(const std::vector<uint16_t>& rawData, int width, int height, InputBitDepth bitDepth) {
    if (rawData.size() != static_cast<size_t>(width * height))
        throw std::runtime_error("Input size mismatch");

    Image img(width, height);
    float maxVal = (bitDepth == InputBitDepth::Bit8) ? 255.0f :
                   (bitDepth == InputBitDepth::Bit10) ? 1023.0f :
                   1.0f;

    for (size_t i = 0; i < rawData.size(); ++i) {
        img.data[i] = static_cast<float>(rawData[i]) / maxVal;
    }
    return img;
}

// 16bitリトル・ビッグエンディアン読み取り
inline uint16_t readUInt16(const uint8_t* bytes, bool littleEndian) {
    if (littleEndian) {
        return static_cast<uint16_t>(bytes[0]) | (static_cast<uint16_t>(bytes[1]) << 8);
    } else {
        return static_cast<uint16_t>(bytes[1]) | (static_cast<uint16_t>(bytes[0]) << 8);
    }
}

// エンディアン変換：double
inline void swapDouble(double& val) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&val);
    std::swap(p[0], p[7]);
    std::swap(p[1], p[6]);
    std::swap(p[2], p[5]);
    std::swap(p[3], p[4]);
}

// 新しいImage(float*) 用 raw読み込み関数
inline bool loadImageFromRaw(const std::string& filename, Image& image, int bitDepth, bool littleEndian) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return false;
    }

    const size_t pixelCount = static_cast<size_t>(image.width) * image.height;

    if (bitDepth == 8) {
        std::vector<uint8_t> buffer(pixelCount);
        if (!file.read(reinterpret_cast<char*>(buffer.data()), buffer.size())) {
            std::cerr << "Failed to read 8-bit image data." << std::endl;
            return false;
        }

        const float invMax = 1.0f / 255.0f;
        for (size_t i = 0; i < pixelCount; ++i) {
            image.data[i] = static_cast<float>(buffer[i]) * invMax;
        }
    }
    else if (bitDepth == 10) {
        std::vector<uint8_t> buffer(pixelCount * 2);
        if (!file.read(reinterpret_cast<char*>(buffer.data()), buffer.size())) {
            std::cerr << "Failed to read 10-bit image data." << std::endl;
            return false;
        }

        const float invMax = 1.0f / 1023.0f;
        for (size_t i = 0; i < pixelCount; ++i) {
            uint16_t value = readUInt16(&buffer[i * 2], littleEndian) & 0x03FF;
            image.data[i] = static_cast<float>(value) * invMax;
        }
    }else if (bitDepth == 32) {
        // 32bit float → float (そのまま)
        size_t byteSize = pixelCount * sizeof(float);
        std::vector<float> buffer(pixelCount);
        if (!file.read(reinterpret_cast<char*>(buffer.data()), byteSize)) {
            std::cerr << "Failed to read 32-bit float image data." << std::endl;
            return false;
        }

        // エンディアン変換（必要なら）
        if (!littleEndian) {
            for (size_t i = 0; i < pixelCount; ++i) {
                uint8_t* p = reinterpret_cast<uint8_t*>(&buffer[i]);
                std::swap(p[0], p[3]);
                std::swap(p[1], p[2]);
            }
        }

        // コピー
        std::memcpy(image.data, buffer.data(), byteSize);
    }else if (bitDepth == 64) {
        size_t byteSize = pixelCount * sizeof(double);
        std::vector<double> buffer(pixelCount);
        if (!file.read(reinterpret_cast<char*>(buffer.data()), byteSize)) {
            std::cerr << "Failed to read 64-bit float image data." << std::endl;
            return false;
        }

        if (!littleEndian) {
            for (size_t i = 0; i < pixelCount; ++i) {
                swapDouble(buffer[i]);
            }
        }

        // double → floatに変換して格納
        for (size_t i = 0; i < pixelCount; ++i) {
            image.data[i] = static_cast<float>(buffer[i]);
        }
    }
    else {
        std::cerr << "Unsupported bit depth: " << bitDepth << std::endl;
        return false;
    }

    file.close();
    return true;
}


inline std::vector<uint16_t> saveImage(const Image& img, InputBitDepth bitDepth) {
    float maxVal = (bitDepth == InputBitDepth::Bit8) ? 255.0f :
                   (bitDepth == InputBitDepth::Bit10) ? 1023.0f :
                   1.0f;

    std::vector<uint16_t> output(img.width * img.height);
    for (size_t i = 0; i < output.size(); ++i) {
        float val = img.data[i] * maxVal;
        val = std::max(0.0f, std::min(val, maxVal));
        output[i] = static_cast<uint16_t>(val + 0.5f);
    }
    return output;
}


inline bool saveImageToRaw(const std::string& filename, const Image& image, int bitDepth, bool littleEndian) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Failed to open file for saving: " << filename << std::endl;
        return false;
    }

    const size_t pixelCount = static_cast<size_t>(image.width) * image.height;

    if (bitDepth == 8) {
        // float → uint8_t
        std::vector<uint8_t> buffer(pixelCount);
        for (size_t i = 0; i < pixelCount; ++i) {
            float val = image.data[i] * 255.0f;
            val = std::clamp(val, 0.0f, 255.0f);
            buffer[i] = static_cast<uint8_t>(val + 0.5f);
        }

        if (!file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size())) {
            std::cerr << "Failed to write 8-bit image data to file." << std::endl;
            return false;
        }
    }
    else if (bitDepth == 10) {
        // float → uint16_t (10bit)
        std::vector<uint8_t> buffer(pixelCount * 2);
        for (size_t i = 0; i < pixelCount; ++i) {
            float val = image.data[i] * 1023.0f;
            val = std::clamp(val, 0.0f, 1023.0f);
            uint16_t value = static_cast<uint16_t>(val + 0.5f);

            if (littleEndian) {
                buffer[i * 2] = value & 0xFF;
                buffer[i * 2 + 1] = (value >> 8) & 0xFF;
            } else {
                buffer[i * 2] = (value >> 8) & 0xFF;
                buffer[i * 2 + 1] = value & 0xFF;
            }
        }

        if (!file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size())) {
            std::cerr << "Failed to write 10-bit image data to file." << std::endl;
            return false;
        }
    }
    else if (bitDepth == 32) {
        // float → float (そのまま書き出し)
        size_t byteSize = pixelCount * sizeof(float);
        std::vector<float> buffer(pixelCount);

        // 必要ならエンディアン変換
        if (littleEndian) {
            std::memcpy(buffer.data(), image.data, byteSize);
        } else {
            for (size_t i = 0; i < pixelCount; ++i) {
                float val = image.data[i];
                uint8_t* p = reinterpret_cast<uint8_t*>(&val);
                std::swap(p[0], p[3]);
                std::swap(p[1], p[2]);
                buffer[i] = val;
            }
        }

        if (!file.write(reinterpret_cast<const char*>(buffer.data()), byteSize)) {
            std::cerr << "Failed to write 32-bit float image data to file." << std::endl;
            return false;
        }
    }
    else {
        std::cerr << "Unsupported bit depth for saving: " << bitDepth << std::endl;
        return false;
    }

    file.close();
    return true;
}