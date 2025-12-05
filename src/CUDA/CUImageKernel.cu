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




// __global__ void reduceSumKernel(const float* data, double* blockSum, int N)
// {
//     extern __shared__ double s[];

//     int idx = blockDim.x * blockIdx.x + threadIdx.x;
//     int tid = threadIdx.x;

//     double v = 0.0;
//     if (idx < N) v = data[idx];

//     s[tid] = v;
//     __syncthreads();

//     // reduction in shared memory
//     for (int step = blockDim.x / 2; step > 0; step >>= 1) {
//         if (tid < step) {
//             s[tid] += s[tid + step];
//         }
//         __syncthreads();
//     }

//     if (tid == 0) blockSum[blockIdx.x] = s[0];
// }

// __global__ void normalizeKernel(float* data, int N, double sum)
// {
//     int idx = blockIdx.x * blockDim.x + threadIdx.x;
//     if (idx < N) {
//         data[idx] /= (float)sum;
//     }
// }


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

        cudaError_t error = cudaGetLastError();
        if (error != cudaSuccess) {
            std::cerr << "CUDA Kernel launch 出力: " << cudaGetErrorString(error) << std::endl;
            throw std::runtime_error("CUDA kernel launch failed");
        }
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

    // void Shift(float* data, int width, int height, int depth, float dx, float dy, float dz)
    // {
    //     dim3 blockDim(8, 8, 8);
    //     dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);

    //     float* dev_out;
    //     cudaMalloc((void**)&dev_out, sizeof(float) * width * height * depth);

    //     shiftKernel<<<gridDim, blockDim>>>(data, dev_out,
    //                                         width, height, depth,
    //                                         dx, dy, dz);
    //     cudaDeviceSynchronize();
    //     CUDAErrorCheck();
    //     cudaMemcpy(data, dev_out, sizeof(float) * width * height * depth, cudaMemcpyDeviceToDevice);
    //     cudaFree(dev_out);
    // }

    // void NormalizeSum1(float* data, int width, int height, int depth)
    // {
    //     dim3 blockDim(8, 8, 8);
    //     dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);
    //     double* blocksum;
    //     int n = width*height*depth;
    //     reduceSumKernel<<<gridDim, blockDim>>>(data, blocksum, N);
    //     CUDAErrorCheck();
    //     // ホスト側で合計を計算
    //     std::vector<double> h_blocksum(gridDim.x * gridDim.y * gridDim.z);
    //     cudaMemcpy(h_blocksum.data(), blocksum, sizeof(double) * h_blocksum.size(), cudaMemcpyDeviceToHost);
    //     double totalSum = 0.0;
    //     for (double val : h_blocksum) {
    //         totalSum += val;
    //     }
    //     cudaFree(blocksum);
        
    // }

}