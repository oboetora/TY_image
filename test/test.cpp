#include <iostream>
#include <vector>
#include "Image/Image.h"
#include "Image/IO.h"
#include "Image/Filter.h"

int main() {
    const int width = 1280, height = 1024;
    Image img(width, height);

    bool success = loadImageFromRaw("C:\\Users\\oboetora\\LEPP\\DsTau\\source\\TY_image\\test\\image\\test.raw", img, 8, false);
    if (!success) return 1;
    std::cout << img.data[0]*255 <<std::endl;
    invert(img);

    auto saved = saveImage(img, InputBitDepth::Bit8);
    std::cout << "First pixel value (uint8): " << saved[0] << std::endl;

    saveImageToRaw("C:\\Users\\oboetora\\LEPP\\DsTau\\source\\TY_image\\test\\image\\output_8bit.raw", img, 8, false);

    return 0;
}
