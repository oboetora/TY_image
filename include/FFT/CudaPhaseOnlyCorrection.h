#pragma once

#include "utility.h"
#include "Image/CUImageND.h"
#include "FFT/CuFFTWrapper.h" // CuFFTWrapperを使用するため
#include <optional>


class CudaPhaseOnlyCorrection{
private:
    CuFFTWrapper m_fftWrapper;
    int m_width;
    int m_height;
    int m_depth;

    CUImageND m_fftdata1;
    CUImageND m_fftdata2;
    CUImageND m_fftPOCResult;
    CUImageND m_POCResult;

public:
    CudaPhaseOnlyCorrection(int width, int height, int depth);
    ~CudaPhaseOnlyCorrection() = default;

    point POC(CUImageND& image1, CUImageND& image2);

};