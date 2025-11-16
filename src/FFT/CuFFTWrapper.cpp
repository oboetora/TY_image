// src/FFT/CuFFTWrapper.cpp
#include "FFT/CuFFTWrapper.h"
#include "Image/CUImageND.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>



CuFFTWrapper::CuFFTWrapper(int width, int height, int depth) : plan(0), m_width(width),m_height(height),m_depth(depth){
    CUFFT_CHECK(cufftPlan3d(&plan, m_depth, m_height, m_width, CUFFT_R2C));
    CUFFT_CHECK(cufftPlan3d(&inverseplan, m_depth, m_height, m_width, CUFFT_C2R));
    
}

CuFFTWrapper::~CuFFTWrapper() {
    if (plan != 0) {
        CUFFT_CHECK(cufftDestroy(plan));
    }
}

void CuFFTWrapper::forwardFFT(CUImageND& image, CUImageND& output) {
    CUFFT_CHECK(cufftExecR2C(plan, (float*)image.getGpuData(), (ComplexF*)output.getGpuComplexData()));
}

void CuFFTWrapper::inverseFFT(CUImageND& compImage, CUImageND& output) {
    CUFFT_CHECK(cufftExecC2R(inverseplan, (cufftComplex*)compImage.getGpuComplexData(), (float*)output.getGpuData()));
}