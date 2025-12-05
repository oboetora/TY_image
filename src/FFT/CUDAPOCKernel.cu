#include "Image/CUImageND.h"
#include "FFT/CUDAPOCKernel.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>

__global__ void crossSpectrum(ComplexF *data1, ComplexF *data2, ComplexF* output, int width, int height, int depth){
    
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int idy = blockIdx.y * blockDim.y + threadIdx.y;
    int idz = blockIdx.z * blockDim.z + threadIdx.z;
    
    if (idx < width && idy < height && idz < depth) {
        int i = idz * height * width + idy * width + idx;

        float r1 = data1[i].x;
        float i1 = data1[i].y;

        float conjr2 = data2[i].x;
        float conji2 = -data2[i].y;

        float mag2 = r1*r1 + i1*i1;
        float mag1 = conjr2*conjr2 + conji2*conji2;
        float mag = std::sqrt(mag1*mag2);
        if (mag < 1e-8f) mag = 1e-8f;

        float cs_r = (r1*conjr2 - i1*conji2)/mag;
        float cs_i = (r1*conji2 + i1*conjr2)/mag;
      

        output[i].x = cs_r;
        output[i].y = cs_i;
    }
}

namespace CUImageKernel{
    void CrossSpectrum(ComplexF* data1, ComplexF* data2, ComplexF* output, int width, int height, int depth){
        dim3 blockDim(8, 8, 8);
        dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);
        crossSpectrum<<<gridDim, blockDim>>>(data1, data2, output, width, height, depth);
        cudaDeviceSynchronize();
        CUDA_CHECK(cudaGetLastError());
    }
}