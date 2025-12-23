// include/CUDA/kernels.h
#pragma once

#include <cuda_runtime.h>
namespace CUImageKernel{
    void Scale(float* data, int width, int height, int depth, float factor);

    void Max(const float* data, int width, int height, int depth, float* out_max_val, int* out_index);

    float BrightnessPixelsMean(const float* data, int width, int height, int depth, float percent);

    void Clip(float* data, int width, int height, int depth, float threshold);
}