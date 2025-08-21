#include "Image/ImageND.h"

ImageND crop(const ImageND & input, int x0, int y0, int z0, int cropped_width, int cropped_height, int cropped_depth) {
    ImageND cropped(cropped_width, cropped_height, cropped_depth);
    for (int z = 0; z < cropped_depth; ++z) {
        for (int y = 0; y < cropped_height; ++y) {
            for (int x = 0; x < cropped_width; ++x) {
                float tmp = input.at(x + x0, y + y0, z + z0);
                cropped.at(x, y, z) = tmp;
            }
        }
    }
    return cropped;
}