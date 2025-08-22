#include "Image/Filter.h"
#include <vector>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <numeric>
#include <functional>
#include <float.h> // FLT_MAX

#include <cuda_runtime.h>
#include <device_launch_parameters.h>

//CUDA error check
#define CUDA_CHECK(err){ \
    if (err != cudaSuccess) { \
        throw std::runtime_error(cudaGetErrorString(err)); \
    } \
}

namespace internal_GPU{
    //std::clampの代用
    __device__ inline int clamp_device(int val, int low, int high){
        return max(low,min(val,high));
    }

    //3Dindex計算
    __device__ inline size_t idx(int x,int y,int z,int width, int height){
        return (size_t)z * width * height + (size_t)y * width + (size_t)x;
    }

    //量子化

    //画像全体の最大、最小値を見つける
    __global__ void find_min_max(const float* input, float* partial_results, size_t n){
        __shared__ float s_min_max[256*2]; //block_size*2

        int tid = threadIdx.x;
        int block_size = blockDim.x;

        float local_min = FLT_MAX;
        float local_max = -FLT_MAX;

        for(size_t i=blockIdx.x*blockDim.x + tid;i<n;i+=gridDim.x*blockDim.x){
            float value = input[i];
            local_min = fminf(local_min, value);
            local_max = fmaxf(local_max, value);
        }
        s_min_max[tid] = local_min;
        s_min_max[tid + block_size] = local_max;
        __syncthreads();

        for(int s = block_size/2 ;s>0;s>>=1){
            if(tid <s){
                s_min_max[tid] = fminf(s_min_max[tid], s_min_max[tid + s]);
                s_min_max[tid + block_size] = fmaxf(s_min_max[tid + block_size], s_min_max[tid + block_size + s]);
            }
            __syncthreads();
        }

        if(tid == 0){
            partial_results[blockIdx.x*2] = s_min_max[0];
            partial_results[blockIdx.x*2 + 1] = s_min_max[block_size];
        }
    }

    //float画像を10bitに量子化
    __global__ void quantize_image(const float* input, uint16_t* output, size_t n, float min_val, float inv_range_diff){
        int index = blockIdx.x*blockDim.x + threadIdx.x;
        if(index < n){
            float normalized = (input[index] - min_val) * inv_range_diff;
            output[index] = static_cast<uint16_t>(normalized * 1023.0f+0.5f);
        }
    }

    //フィルタカーネル
    __global__ void medianFilter_10bit(const uint16_t* input, uint16_t* output, int width, int height, int depth, int filter_size){
        const int half_size = filter_size / 2;
        const int HISTOGRAM_SIZE = 1024;

        extern __shared__ int histogram[];//動的共有メモリ

        int y = (depth == 1) ? blockIdx.x : blockIdx.x % height;
        int z = (depth == 1) ? 0 : blockIdx.x / height;

        int tid = threadIdx.x;
        int block_size = blockDim.x;

        for(int i = tid; i < HISTOGRAM_SIZE; i += block_size){
            histogram[i] = 0;
        }
        __syncthreads();

        if(depth == 1){//2D
            for(int ky = -half_size;ky <= half_size; ++ky){
                for(int kx = tid-half_size; kx <= half_size;kx += block_size){
                    int ny = clamp_device(y + ky,0,height-1);
                    // ★ 修正点3: 0 + kx をクランプする
                    int nx = clamp_device(0 + kx,0,width-1); 
                    atomicAdd(&histogram[input[ny*width + nx]],1);
                }
            }
        } else {//3D
            for(int k_idx = tid; k_idx < filter_size * filter_size * filter_size; k_idx += block_size){
                int kz = k_idx / (filter_size*filter_size) - half_size;
                int rem = k_idx % (filter_size*filter_size);
                int ky = rem / filter_size - half_size;
                int kx = rem % filter_size - half_size;

                int nz = clamp_device(z + kz, 0, depth - 1);
                int ny = clamp_device(y + ky, 0, height - 1);
                // ★ 修正点3: 0 + kx をクランプする
                int nx = clamp_device(0 + kx, 0, width - 1); 

                atomicAdd(&histogram[input[idx(nx,ny,nz,width,height)]], 1);
            }
        }
        __syncthreads();

        const int kernel_elem_count = (depth == 1) ? (filter_size * filter_size) : (filter_size * filter_size * filter_size);
        const int median_threshold = (kernel_elem_count / 2) + 1;

        for(int x=0;x<width;++x){
            if(tid == 0){
                int count = 0;
                for(int i=0;i<HISTOGRAM_SIZE;++i){
                    count += histogram[i];
                    if(count >= median_threshold){
                        output[idx(x, y, z, width, height)] = i;
                        // ★ 修正点2: ループを抜ける break を追加
                        break; 
                    }
                } 
            }
            __syncthreads();

            if(x<width-1){
                int leaving_col = x - half_size;
                int entering_col = x + half_size + 1;
                
                int kernel_elem_plane = (depth == 1) ? filter_size : (filter_size * filter_size);
                for(int k_idx_plane = tid; k_idx_plane < kernel_elem_plane; k_idx_plane += block_size){
                    int kz = (depth > 1) ? (k_idx_plane / filter_size - half_size) : 0;
                    int ky = (depth > 1) ? (k_idx_plane % filter_size - half_size) : (k_idx_plane - half_size);

                    int nz = clamp_device(z + kz, 0, depth - 1);
                    int ny = clamp_device(y + ky, 0, height - 1);

                    int l_nx = clamp_device(leaving_col, 0, width - 1);
                    int e_nx = clamp_device(entering_col, 0, width - 1);

                    atomicSub(&histogram[input[idx(l_nx,ny,nz,width,height)]], 1);
                    atomicAdd(&histogram[input[idx(e_nx,ny,nz,width,height)]], 1);
                }
                __syncthreads();
            }
        }
    }

    //逆量子化
    __global__ void dequantize_image(const uint16_t* input, float* output,size_t n, float min_val, float range_diff){
        int index = blockIdx.x*blockDim.x + threadIdx.x;
        if(index < n){
            const float inv_max_val = 1.0f/1023.0f;
            float normalized_val = static_cast<float>(input[index])*inv_max_val;
            output[index] = normalized_val * range_diff + min_val;
        }
    }
}

ImageND medianFilterGPU(const ImageND& inputImage, int filter_size){
    if(filter_size % 2 ==0 || filter_size < 1){
        throw std::invalid_argument("Filter size must be a positive odd number.");
    }

    const size_t pixel_count = inputImage.size();
    if(pixel_count == 0){
        return ImageND(inputImage.width, inputImage.height, inputImage.depth);
    }

    float *d_input,*d_output;
    uint16_t *d_image,*d_filtered;
    CUDA_CHECK(cudaMalloc(&d_input, pixel_count * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_output, pixel_count * sizeof(float)));
    CUDA_CHECK(cudaMalloc(&d_image, pixel_count * sizeof(uint16_t)));
    CUDA_CHECK(cudaMalloc(&d_filtered, pixel_count * sizeof(uint16_t)));

    CUDA_CHECK(cudaMemcpy(d_input, inputImage.data, pixel_count * sizeof(float), cudaMemcpyHostToDevice));

    const int threads_per_block = 256;
    const int blocks = (pixel_count + threads_per_block - 1) / threads_per_block;
    float *d_partial_results;
    CUDA_CHECK(cudaMalloc(&d_partial_results, blocks * 2 * sizeof(float)));
    internal_GPU::find_min_max<<<blocks, threads_per_block>>>(d_input, d_partial_results, pixel_count);

    std::vector<float> h_partial_results(blocks * 2);
    CUDA_CHECK(cudaMemcpy(h_partial_results.data(), d_partial_results, blocks * 2 * sizeof(float), cudaMemcpyDeviceToHost));

    float min_val = h_partial_results[0];
    float max_val = h_partial_results[1];
    for(int i = 1; i< blocks;++i){
        min_val = std::min(min_val, h_partial_results[i * 2]);
        max_val = std::max(max_val, h_partial_results[i * 2 + 1]);
    }
    float range_diff = max_val - min_val;
    CUDA_CHECK(cudaFree(d_partial_results));

    if(range_diff < 1e-6f){
        // ... メモリ解放 ...
        return inputImage;
    }

    const int num_block_elemwise = (pixel_count + threads_per_block - 1) / threads_per_block;
    internal_GPU::quantize_image<<<num_block_elemwise, threads_per_block>>>(d_input, d_image, pixel_count, min_val, 1.0f / range_diff);

    const int grid_size = (inputImage.depth == 1) ? inputImage.height : inputImage.depth * inputImage.height;
    //動的共有メモリのサイズを指定
    const size_t shared_mem_size = 1024 * sizeof(int); 
    internal_GPU::medianFilter_10bit<<<grid_size, threads_per_block, shared_mem_size>>>(d_image, d_filtered, inputImage.width, inputImage.height, inputImage.depth, filter_size);

    internal_GPU::dequantize_image<<<num_block_elemwise, threads_per_block>>>(d_filtered, d_output, pixel_count, min_val, range_diff);

    ImageND outputImage(inputImage.width, inputImage.height, inputImage.depth);
    CUDA_CHECK(cudaMemcpy(outputImage.data, d_output, pixel_count * sizeof(float), cudaMemcpyDeviceToHost));

    // ... メモリ解放 ...
    return outputImage;
}