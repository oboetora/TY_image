#pragma once
#include "Image.h"
#include <vector>
#include <algorithm>
#include <cstdint>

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
