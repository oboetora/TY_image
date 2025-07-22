#include <iostream>
#include <vector>
#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Filter.h"
#include <string>
#include <cstdlib>  // for std::atoi

int main(int argc, char* argv[]) {
    if (argc != 9) {
        std::cerr << "Usage:\n"
                  << argv[0] << " <input_path> <output_path> <width> <height> <depth> <bitDepthIn> <bitDepthOut> <littleEndian>\n";
        return 1;
    }

    std::string inputPath = argv[1];
    std::string outputPath = argv[2];
    int width = std::atoi(argv[3]);
    int height = std::atoi(argv[4]);
    int depth = std::atoi(argv[5]);
    int bitDepthIn = std::atoi(argv[6]);
    int bitDepthOut = std::atoi(argv[7]);
    bool littleEndian = std::atoi(argv[8]) != 0;

    ImageND img(width, height, depth);

    if (!loadImageAuto(inputPath, img, bitDepthIn, littleEndian)) {
        std::cerr << "Failed to load image.\n";
        return 1;
    }

    std::cout << "First pixel before inversion: " << img.data[0] << std::endl;

    invert(img);  // 反転関数（別途実装済みと仮定）

    std::cout << "First pixel after inversion: " << img.data[0] << std::endl;

    if (!saveImageAuto(outputPath, img, bitDepthOut, littleEndian)) {
        std::cerr << "Failed to save image.\n";
        return 1;
    }

    ImageND fimg(width, height, depth);

    if(!loadImageAuto(outputPath, fimg, bitDepthOut, littleEndian)){
        std::cerr << "Failed to load image.\n";
        return 1;
    }
    std::cout << "Load 32bit Image success" << std::endl;

    std::cout << "First pixel after inversion: " << fimg.data[0] << std::endl;

<<<<<<< HEAD
=======
    saveImageToRaw("../test/image/output_8bit.raw", img, 8, false);
>>>>>>> f47e726d46c9fece1b374b9295410ab6d20cbb34

    return 0;
}