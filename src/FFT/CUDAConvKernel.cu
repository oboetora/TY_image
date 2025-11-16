#include "Image/CUImageND.h"
#include "FFT/CUDAConvKernel.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>

// Function to perform deconvolution with Wiener filter in frequency domain
__global__ void wienerDeconvolutionKernel(ComplexF *data,
                                          const ComplexF *kernel,
                                          const ComplexF *noise,
                                          float signalPower,
                                          float epsilon,
                                          int width, int height, int depth)
{
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int idy = blockIdx.y * blockDim.y + threadIdx.y;
    int idz = blockIdx.z * blockDim.z + threadIdx.z;

    if (idx < width && idy < height && idz < depth) {
        int i = idz * height * width + idy * width + idx;

        float kR = kernel[i].x;
        float kI = kernel[i].y;
        float kMag = kR * kR + kI * kI;

        float nR = noise[i].x;
        float nI = noise[i].y;
        float nMag = nR * nR + nI * nI;

        // Wiener filter denominator
        float noise_term = nMag / signalPower;
        float denominator = kMag + noise_term;

        // conj(H)
        float kConjR = kR;
        float kConjI = -kI;

        // data * conj(H)
        float dR = data[i].x;
        float dI = data[i].y;
        float numR = (dR*kR + dI*kI) / denominator;
        float numI = (dI*kR - dR*kI) / denominator;
        // std::cout << numR << " : " << numI << std::endl;    
        if(denominator < epsilon){
            data[i].x = 0.0;
            data[i].y = 0.0;
        }else{
        data[i].x = numR;
        data[i].y = numI;
        }
    }
}


namespace CUImageKernel{
    void WienerDeconvolution(ComplexF* data, ComplexF* kernel, ComplexF* noise, float signalPower, float epsilon, int width, int height, int depth){
        dim3 blockDim(8, 8, 8);
        dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);
        wienerDeconvolutionKernel<<<gridDim, blockDim>>>(data, kernel, noise, signalPower, epsilon, width, height, depth);
        cudaDeviceSynchronize();
        CUDA_CHECK(cudaGetLastError());
    }
}