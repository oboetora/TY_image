// src/FFT/CuFFTWrapper.cpp
#include "FFT/CuFFTWrapper.h"
#include "Image/CUImageND.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>

CuFFTWrapper::CuFFTWrapper() : plan(0){
}

CuFFTWrapper::~CuFFTWrapper() {
    if (plan != 0) {
        CUFFT_CHECK(cufftDestroy(plan));
    }
}

void CuFFTWrapper::forwardFFT(CUImageND& image, CUImageND& output) {
    int width = image.getW();
    int height = image.getH();
    int depth = image.getD();
    CUFFT_CHECK(cufftPlan3d(&plan, width, height, depth, CUFFT_R2C));
    CUFFT_CHECK(cufftExecR2C(plan, (float*)image.getGpuData(), (ComplexF*)output.getGpuComplexData()));
}

void CuFFTWrapper::inverseFFT(CUImageND& compImage, CUImageND& output) {
    int width = compImage.getW();
    int height = compImage.getH();
    int depth = compImage.getD();
    CUFFT_CHECK(cufftPlan3d(&plan, width, height, depth, CUFFT_C2R));
    CUFFT_CHECK(cufftExecC2R(plan, (cufftComplex*)compImage.getGpuComplexData(), (float*)output.getGpuData()));
}