// src/CUDA/kernels.cu
#include <cuda_runtime.h>
#include <iostream>
#include "Image/CUImageKernel.h"
// CUDA カーネル
__global__ void scaleKernel(float* data, int width, int height, int depth, float factor) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int z = blockIdx.z * blockDim.z + threadIdx.z;

    if (x < width && y < height && z < depth) {
        int index = z * height * width + y * width + x;
        data[index] *= factor;
    }
}

namespace CUImageKernel {
    // C++ ラッパー関数
    void Scale(float* data, int width, int height, int depth, float factor) {
        // スレッド数とブロックサイズを定義
        dim3 blockDim(16, 16, 1);
        dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);

        // CUDA カーネルを起動
        scaleKernel<<<gridDim, blockDim>>>(data, width, height, depth, factor);
        cudaDeviceSynchronize();

        cudaError_t error = cudaGetLastError();
        if (error != cudaSuccess) {
            std::cerr << "CUDA Kernel launch 出力: " << cudaGetErrorString(error) << std::endl;
            throw std::runtime_error("CUDA kernel launch failed");
        }
    }
}