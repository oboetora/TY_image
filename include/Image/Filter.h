#pragma once
#include "ImageND.h"

inline void invert(ImageND& img) {
    int total = img.width * img.height * img.depth;
    for (int i = 0; i < total; ++i) {
        img.data[i] = 1.0f - img.data[i];
    }
}

