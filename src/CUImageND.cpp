// src/Image/CUImageND.cpp
#include "Image/CUImageND.h"
#include "Image/CUImageKernel.h"
#include <cuda_runtime.h>
#include <iostream>
#include "utility.h"



void MemoryCheck() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(),
                             reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
                             sizeof(pmc))) {
        std::cout << "Memory checker in CUImageND: " << "RSS (Working Set): "
                  << pmc.WorkingSetSize / (1024.0 * 1024.0) << " MB, "
                  << "Private (Committed): "
                  << pmc.PrivateUsage / (1024.0 * 1024.0) << " MB" << std::endl;
    } else {
        std::cerr << "Failed to get memory info." << std::endl;
    }
}


CUImageND::CUImageND(ImageND* image) : imageND(image), m_dev_data(0), m_dev_complexdata(0), m_isComplex(false), m_ownsData(true) {
    if (!isCudaAvailable()) {
        throw std::runtime_error("CUDA is not available");
    }
    m_width = imageND->width;
    m_depth = imageND->depth;
    m_height = imageND->height;
    allocateGpuMemory();
    CUDA_CHECK(cudaMemcpy(m_dev_data, imageND->data, sizeof(float) * imageND->width * imageND->height * imageND->depth, cudaMemcpyHostToDevice));
}

CUImageND::CUImageND(int width, int height, int depth, bool isComplex) : imageND(nullptr), m_dev_data(0), m_dev_complexdata(0), m_isComplex(isComplex), m_ownsData(true) {
    if (!isCudaAvailable()) {
        throw std::runtime_error("CUDA is not available");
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
    return m_dev_data;
}


ComplexF* CUImageND::getGpuComplexData() const {
    if (!m_isComplex) {
        throw std::runtime_error("Image data is not complex, use getGpuData()");
    }
    return m_dev_complexdata;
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
    CUDA_CHECK(cudaMemcpy(image->data, m_dev_data, sizeof(float) * m_width * m_height * m_depth, cudaMemcpyDeviceToHost));
}

void CUImageND::copyToHostComplex(ComplexF* fftimage) const{
    if (!m_isComplex) {
         throw std::runtime_error("Image data is not complex, use copyToHost");
    }
    CUDA_CHECK(cudaMemcpy((ComplexF*) fftimage, (ComplexF*) m_dev_complexdata, sizeof(ComplexF) * m_width * m_height * m_depth, cudaMemcpyDeviceToHost));
}

void CUImageND::copyToDevice(ImageND* image) const{
    if(m_isComplex){
        throw std::runtime_error("Image data is complex, use copyComplexToDevice");
    }
    if(m_width != image->width || m_height != image->height || m_depth != image->depth){
        throw std::runtime_error("Image size is not match to the memory");
    }
    CUDA_CHECK(cudaMemcpy((float*)m_dev_data, (float*)image->data, sizeof(float)*m_width*m_height*m_depth, cudaMemcpyHostToDevice));
}

void CUImageND::scale(float factor) {
    CUImageKernel::Scale(m_dev_data, m_width, m_height, m_depth, factor); // CUDAKernels::launchScaleKernel を呼び出す
    cudaDeviceSynchronize(); // エラーチェックのために同期
    
}



voxel CUImageND::max_voxel(){
    voxel output;
    float max_val;
    int max_index;
    CUImageKernel::Max(m_dev_data,m_width,m_height,m_depth,&max_val,&max_index);

    output.x = max_index % m_width;
    output.y = (max_index / m_width) % m_height;
    output.z = max_index / (m_width * m_height);
    output.value = max_val;
    
    return output;
}

void CUImageND::normalize(){
    voxel maximumvoxel = max_voxel();
    float maxval = maximumvoxel.value;
    std::cout << maximumvoxel.value << std::endl;
    scale(1.0/maxval);
}

void CUImageND::backgroundclip(float percent){
    float background = CUImageKernel::BrightnessPixelsMean(m_dev_data, m_width, m_height, m_depth, 0.05);
    CUImageKernel::Clip(m_dev_data, m_width, m_height, m_depth, background);
}

void CUImageND::allocateGpuMemory() {
    cudaError_t cudaErr;
    if (!m_isComplex) {
        cudaErr = cudaMalloc((void**)&m_dev_data, sizeof(float) * m_width * m_height * m_depth);

    } else {
        cudaErr = cudaMalloc((void**)&m_dev_complexdata, sizeof(ComplexF) * m_width * m_height * m_depth);
    }

    if (cudaErr != cudaSuccess) {
         freeGpuMemory();
        std::cerr << "CUDA Error: " << cudaGetErrorString(cudaErr) << std::endl;
        throw std::runtime_error("cudaMalloc failed");
    }
}

void CUImageND::freeGpuMemory() {
    cudaError_t cudaErr;
    if (!m_isComplex && m_dev_data != 0) {
        cudaErr = cudaFree(m_dev_data);
        if (cudaErr != cudaSuccess) {
            std::cerr << "CUDA Error: " << cudaGetErrorString(cudaErr) << std::endl;
        }
        m_dev_data = 0;
    } else if (m_isComplex && m_dev_complexdata != 0) {
        cudaErr = cudaFree(m_dev_complexdata);
         if (cudaErr != cudaSuccess) {
            std::cerr << "CUDA Error: " << cudaGetErrorString(cudaErr) << std::endl;
        }
        m_dev_complexdata = 0;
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


bool initializeCUDA(){
    int deviceCount = 0;
    cudaError_t error = cudaGetDeviceCount(&deviceCount);
    if (error != cudaSuccess || deviceCount == 0) {
        std::cerr << "CUDA is not available. No CUDA-capable devices found." << std::endl;
        return false;
    }
    int deviceId = 0;
    error = cudaSetDevice(deviceId);
    if(error != cudaSuccess){
        std::cerr << "CUDA device setting 出力: " << cudaGetErrorString(error) << std::endl;
        return false;
    }
    return true;
}
