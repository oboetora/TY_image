// src/CUDA/kernels.cu
#include <cuda_runtime.h>
#include <thrust/device_vector.h>
#include <thrust/functional.h>
#include <thrust/reduce.h>
#include <thrust/extrema.h> 

#include <iostream>
#include "utility.h"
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

__global__ void clipKernel(float* __restrict__ data, int width, int height, int depth, float threshold) {
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int z = blockIdx.z * blockDim.z + threadIdx.z;

    if (x < width && y < height && z < depth) {
        int index = z * height * width + y * width + x;
        if(data[index] < threshold) data[index] = 0.0f;
    }
}

__global__ void shiftKernel(const float* src, float* dst,
                            int w, int h, int d,
                            float dx, float dy, float dz)
{
    int x = blockIdx.x * blockDim.x + threadIdx.x;
    int y = blockIdx.y * blockDim.y + threadIdx.y;
    int z = blockIdx.z * blockDim.z + threadIdx.z;

    if (x >= w || y >= h || z >= d) return;

    // 逆変換
    float srcX = x - dx;
    float srcY = y - dy;
    float srcZ = z - dz;

    // wrap-around
    srcX = fmodf(srcX + w, w);
    srcY = fmodf(srcY + h, h);
    srcZ = fmodf(srcZ + d, d);

    int x0 = floorf(srcX);
    int y0 = floorf(srcY);
    int z0 = floorf(srcZ);

    int x1 = (x0 + 1) % w;
    int y1 = (y0 + 1) % h;
    int z1 = (z0 + 1) % d;

    float fx = srcX - x0;
    float fy = srcY - y0;
    float fz = srcZ - z0;

    auto IDX = [&](int X, int Y, int Z) {
        return (Z * h + Y) * w + X;
    };

    float c000 = src[IDX(x0, y0, z0)];
    float c100 = src[IDX(x1, y0, z0)];
    float c010 = src[IDX(x0, y1, z0)];
    float c110 = src[IDX(x1, y1, z0)];
    float c001 = src[IDX(x0, y0, z1)];
    float c101 = src[IDX(x1, y0, z1)];
    float c011 = src[IDX(x0, y1, z1)];
    float c111 = src[IDX(x1, y1, z1)];

    float c00 = c000 * (1 - fx) + c100 * fx;
    float c01 = c001 * (1 - fx) + c101 * fx;
    float c10 = c010 * (1 - fx) + c110 * fx;
    float c11 = c011 * (1 - fx) + c111 * fx;

    float c0 = c00 * (1 - fy) + c10 * fy;
    float c1 = c01 * (1 - fy) + c11 * fy;

    float c = c0 * (1 - fz) + c1 * fz;

    dst[IDX(x,y,z)] = c;
}







namespace CUImageKernel {
    // C++ ラッパー関数
    void CUDAErrorCheck(){
        cudaError_t error = cudaGetLastError();
        if (error != cudaSuccess) {
            std::cerr << "CUDA エラー: " << cudaGetErrorString(error) << std::endl;
            throw std::runtime_error("CUDA operation failed");
        }
    }

    void Scale(float* data, int width, int height, int depth, float factor) {
        // スレッド数とブロックサイズを定義
        dim3 blockDim(8, 8, 8);
        dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);

        // CUDA カーネルを起動
        scaleKernel<<<gridDim, blockDim>>>(data, width, height, depth, factor);
        cudaDeviceSynchronize();

        CUDAErrorCheck();
    }

    void Max(const float* data, int width, int height, int depth, float* out_max_val, int* out_index)
    {
        int size = width*height*depth;
        if (size <= 0) return;

        // 1. 生ポインタ(float*) を Thrustのイテレータ(device_ptr) に変換
        thrust::device_ptr<const float> thrust_ptr(data);

        // 2. max_element を実行 (範囲は thrust_ptr から thrust_ptr + size)
        auto max_iter = thrust::max_element(thrust_ptr, thrust_ptr + size);

        // 3. インデックスの計算
        // イテレータ同士の引き算で距離(インデックス)が出ます
        *out_index = (int)(max_iter - thrust_ptr);

        // 4. 値の取得
        // デリファレンスするとGPUから値を拾ってきます
        *out_max_val = *max_iter;
    }

    float BrightnessPixelsMean(const float* data, int width, int height, int depth, float percent)
    {
        int size = width * height * depth;
        float out_mean;
        if (size <= 0) {
            out_mean = 0.0f;
            return out_mean;
        }

        using thrust::device_ptr;
        using thrust::sort;
        using thrust::plus;
        using thrust::reduce;

        // 1. device_ptr 化
        device_ptr<const float> d_in(data);

        // 2. 上位 5% を抽出するため、一時バッファを確保（GPU）
        thrust::device_vector<float> tmp(size);
        thrust::copy(d_in, d_in + size, tmp.begin());

        // 3. 降順ソート
        thrust::sort(tmp.begin(), tmp.end(), thrust::greater<float>());

        // 4. 上位 5% の要素数
        int topN = static_cast<int>(size * percent);
        if (topN < 1) topN = 1;

        // 5. 上位 topN 個を合計
        float sum = thrust::reduce(tmp.begin(), tmp.begin() + topN, 0.0f, thrust::plus<float>());

        // 6. 平均を出力
        return sum / topN;
    }

    void Clip(float* data, int width, int height, int depth, float threshold){
        // スレッド数とブロックサイズを定義
        dim3 blockDim(8, 8, 8);
        dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);

        // CUDA カーネルを起動
        clipKernel<<<gridDim, blockDim>>>(data, width, height, depth, threshold);
        cudaDeviceSynchronize();
        
        CUDAErrorCheck();
    }
}