#include <iostream>
#include <vector>
#include "Image.h"
#include "IO.h"
#include "Filter.h"

int main() {
    const int width = 4;
    const int height = 4;

    // 1. 仮の8bitデータ作成（すべて100）
    std::vector<uint16_t> rawData(width * height, 100);

    // 2. 画像読み込み（8bit）
    Image img = loadImage(rawData, width, height, InputBitDepth::Bit8);

    std::cout << "== Original Image (float) ==" << std::endl;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            std::cout << img.at(x, y) << " ";
        }
        std::cout << std::endl;
    }

    // 3. 画像反転
    invert(img);

    std::cout << "\n== Inverted Image (float) ==" << std::endl;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            std::cout << img.at(x, y) << " ";
        }
        std::cout << std::endl;
    }

    // 4. 8bitデータとして保存
    auto savedData = saveImage(img, InputBitDepth::Bit8);

    std::cout << "\n== Saved Image (8bit uint16_t) ==" << std::endl;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            std::cout << savedData[y * width + x] << " ";
        }
        std::cout << std::endl;
    }

    return 0;
}
