#pragma once
#include "Image.h"

inline void invert(Image& img) {
    int total = img.width * img.height;
    for (int i = 0; i < total; ++i) {
        img.data[i] = 1.0f - img.data[i];
    }
}
