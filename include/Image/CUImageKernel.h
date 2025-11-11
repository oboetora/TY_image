// include/CUDA/kernels.h
#pragma once

#include <cuda_runtime.h>
namespace CUImageKernel{
    void Scale(float* data, int width, int height, int depth, float factor);
}