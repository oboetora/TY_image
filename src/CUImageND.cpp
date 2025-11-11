// src/Image/CUImageND.cpp
#include "Image/CUImageND.h"
#include "Image/CUImageKernel.h"
#include <cuda_runtime.h>
#include <iostream>


CUImageND::CUImageND(ImageND* image) : imageND(image), dev_data(0), dev_complexdata(0), m_isComplex(false), m_ownsData(true) {
    if (!isCudaAvailable()) {
        throw std::runtime_error("CUDA is not available");
    }
    if (!initializeCuda()) {
        throw std::runtime_error("CUDA initialization failed");
    }
    m_width = imageND->width;
    m_depth = imageND->depth;
    m_height = imageND->height;
    allocateGpuMemory();
    CUDA_CHECK(cudaMemcpy(dev_data, imageND->data, sizeof(float) * imageND->width * imageND->height * imageND->depth, cudaMemcpyHostToDevice));
}

CUImageND::CUImageND(int width, int height, int depth, bool isComplex) : imageND(nullptr), dev_data(0), dev_complexdata(0), m_isComplex(isComplex), m_ownsData(true) {
    if (!isCudaAvailable()) {
        throw std::runtime_error("CUDA is not available");
    }
    if (!initializeCuda()) {
        throw std::runtime_error("CUDA initialization failed");
    }
    m_width = width;
    m_height = height;
    m_depth = depth;
    allocateGpuMemory();
}

CUImageND::~CUImageND() {
    freeGpuMemory();
}

float* CUImageND::getGpuData() const {
    if (m_isComplex) {
        throw std::runtime_error("Image data is complex, use getGpuComplexData()");
    }
    return dev_data;
}


ComplexF* CUImageND::getGpuComplexData() const {
    if (!m_isComplex) {
        throw std::runtime_error("Image data is not complex, use getGpuData()");
    }
    return dev_complexdata;
}

const ImageND* CUImageND::getImageND() const {
    return imageND;
}

void CUImageND::copyToHost(ImageND* image) const {
    if (image->width != m_width || image->height !=  m_height|| image->depth != m_depth) {
        throw std::invalid_argument("Image dimensions do not match");
    }
    if (m_isComplex) {
         throw std::runtime_error("Image data is complex, use copyComplexToHost");
    }
    CUDA_CHECK(cudaMemcpy(image->data, dev_data, sizeof(float) * m_width * m_height * m_depth, cudaMemcpyDeviceToHost));
}

void CUImageND::scale(float factor) {
    CUImageKernel::Scale(dev_data, imageND->width, imageND->height, imageND->depth, factor); // CUDAKernels::launchScaleKernel を呼び出す
    cudaDeviceSynchronize(); // エラーチェックのために同期
}

void CUImageND::allocateGpuMemory() {
    cudaError_t cudaErr;
    if (!m_isComplex) {
        cudaErr = cudaMalloc((void**)&dev_data, sizeof(float) * m_width * m_height * m_depth);
    } else {
        cudaErr = cudaMalloc((void**)&dev_complexdata, sizeof(ComplexF) * m_width * m_height * m_depth);
    }

    if (cudaErr != cudaSuccess) {
         freeGpuMemory();
        std::cerr << "CUDA Error: " << cudaGetErrorString(cudaErr) << std::endl;
        throw std::runtime_error("cudaMalloc failed");
    }
}

void CUImageND::freeGpuMemory() {
    cudaError_t cudaErr;
    if (!m_isComplex && dev_data != 0) {
        cudaErr = cudaFree(dev_data);
        if (cudaErr != cudaSuccess) {
            std::cerr << "CUDA Error: " << cudaGetErrorString(cudaErr) << std::endl;
        }
        dev_data = 0;
    } else if (m_isComplex && dev_complexdata != 0) {
        cudaErr = cudaFree(dev_complexdata);
         if (cudaErr != cudaSuccess) {
            std::cerr << "CUDA Error: " << cudaGetErrorString(cudaErr) << std::endl;
        }
        dev_complexdata = 0;
    }
}

bool CUImageND::isCudaAvailable() const {
    int deviceCount = 0;
    cudaError_t error = cudaGetDeviceCount(&deviceCount);
    if (error != cudaSuccess || deviceCount == 0) {
        std::cerr << "CUDA is not available. No CUDA-capable devices found." << std::endl;
        return false;
    }
    return true;
}

bool CUImageND::initializeCuda() const {
    // CUDA デバイスの初期化などの処理
    // 必要に応じて CUDA コンテキストの作成などを行う
    // 例:
    int deviceId = 0;
    cudaError_t error = cudaSetDevice(deviceId);
    if(error != cudaSuccess){
        std::cerr << "CUDA device setting 出力: " << cudaGetErrorString(error) << std::endl;
        return false;
    }

    return true;
}

