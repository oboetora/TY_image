// CuFFTWrapper.cpp
#include "FFT/CuFFTWrapper.h"

#include <iostream>
#include <stdexcept>

CuFFTWrapper::CuFFTWrapper(ImageND* inputImage) : gpuMemoryAllocated(false) {
    m_hostImage = inputImage;
    width = m_hostImage->width;
    height = m_hostImage->height;
    depth = m_hostImage->depth;
    CUFFT_CHECK(cufftPlan3d(&plan, width, height, depth, CUFFT_R2C));
}

CuFFTWrapper::~CuFFTWrapper() {
    freeGpuMemory();
    CUFFT_CHECK(cufftDestroy(plan));
}

void CuFFTWrapper::forwardFFT() {

    allocateGpuMemory();

    // 2. データをGPUにコピーする
    CUDA_CHECK(cudaMemcpy(dev_input, m_hostImage->data, sizeof(float) * width * height * depth, cudaMemcpyHostToDevice));

    // 4. FFTを実行する
    CUFFT_CHECK(cufftExecR2C(plan, dev_input, dev_output));
}


void CuFFTWrapper::inverseFFT() {

    allocateGpuMemory();

    cufftHandle planInverse;
    CUFFT_CHECK(cufftPlan3d(&planInverse, width, height, depth, CUFFT_C2R)); //CUFFT_D_R2Cに変更

    CUFFT_CHECK(cufftExecC2R(planInverse, dev_output, dev_input));
    CUFFT_CHECK(cufftDestroy(planInverse));
}


cufftComplex* CuFFTWrapper::getGpuData() {
    return dev_output;
}

const cufftComplex* CuFFTWrapper::getGpuData() const {
    return dev_output;
}

int CuFFTWrapper::getWidth() const {
    return width;
}

int CuFFTWrapper::getHeight() const {
    return height;
}

int CuFFTWrapper::getDepth() const {
    return depth;
}


void CuFFTWrapper::allocateGpuMemory() {
    if (!gpuMemoryAllocated) {
        CUDA_CHECK(cudaMalloc((void**)&dev_input, sizeof(float) * width * height * depth));
        CUDA_CHECK(cudaMalloc((void**)&dev_output, sizeof(cufftComplex) * width * height * depth));
        gpuMemoryAllocated = true;
    }
}

void CuFFTWrapper::freeGpuMemory() {
    if (gpuMemoryAllocated) {
        CUDA_CHECK(cudaFree(dev_input));
        CUDA_CHECK(cudaFree(dev_output));
        dev_input = nullptr;
        dev_output = nullptr;
        gpuMemoryAllocated = false;
    }
}


void CuFFTWrapper::getGpuImageData(ImageND& output){
    output.width = width;
    output.height = height;
    output.depth = depth;
    cudaMemcpy(output.data, dev_input, sizeof(float) * width * height * depth, cudaMemcpyDeviceToHost);
    float scale = 1.0f / (width * height * depth);
    for(int z = 0; z < depth; ++z){
        for(int y = 0; y < height; ++y){
            for(int x = 0; x < width; x++){
                output.at(x, y, z) *= scale;
            }
        }
    }
}
