#include "Image/CUImageND.h"
#include "FFT/CUDAConvKernel.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>

// Function to perform deconvolution with Wiener filter in frequency domain
__global__ void wienerDeconvolutionKernel(ComplexF *data, const ComplexF *kernel, const ComplexF *noise, float signalPower, float epsilon, int width, int height, int depth) {
    int idx = blockIdx.x * blockDim.x + threadIdx.x;
    int idy = blockIdx.y * blockDim.y + threadIdx.y;
    int idz = blockIdx.z * blockDim.z + threadIdx.z;

    if (idx < width && idy < height && idz < depth) {
        int i = idz * height * width + idy * width + idx;

        float kernelR = kernel[i].x; float kernelI = kernel[i].y;
        float kernelMag = kernelR * kernelR + kernelI * kernelI;
        float noiseR = noise[i].x; float noiseI = noise[i].y;
        float noiseMag = noiseR*noiseR + noiseI*noiseI;

        float noise_term = noiseMag / signalPower;
        float denominator = kernelMag + noise_term + epsilon;

        float dataR = data[i].x;
        float dataI = data[i].y;
        // Apply Wiener filter
        ComplexF deconv;
        data[i].x = (dataR * kernelR + dataI * kernelI) / denominator;
        data[i].y = (dataI * kernelR - dataR * kernelI) / denominator;
    }
}

namespace CUImageKernel{
    void WienerDeconvolution(ComplexF* data, ComplexF* kernel, ComplexF* noise, float signalPower, float epsilon, int width, int height, int depth){
        dim3 blockDim(16, 16, 1);
        dim3 gridDim((width + blockDim.x - 1) / blockDim.x, (height + blockDim.y - 1) / blockDim.y, (depth + blockDim.z - 1) / blockDim.z);
        wienerDeconvolutionKernel<<<gridDim, blockDim>>>(data, kernel, noise, signalPower, epsilon, width, height, depth);
        cudaDeviceSynchronize();
        CUDA_CHECK(cudaGetLastError());
    }
}