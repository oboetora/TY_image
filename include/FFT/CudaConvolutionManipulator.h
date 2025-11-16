#pragma once

#include "Image/CUImageND.h"
#include "FFT/CuFFTWrapper.h" // CuFFTWrapperを使用するため
#include <optional>

class CudaConvolutionManipulator {
private:
    CUImageND m_fftkernel;
    std::optional<CUImageND> m_fftnoisepattern; // オプションのノイズパターン
    CuFFTWrapper m_fftWrapper;
    int m_width;
    int m_height;
    int m_depth;
    float m_epsilon;
    float m_signalPower;

    CUImageND m_fftdata;

public:
    CudaConvolutionManipulator(float epsilon, float signalPower, const ImageND& kernel, const std::optional<ImageND>& noisePattern = std::nullopt);
    ~CudaConvolutionManipulator() = default;

    // コピーコンストラクタとコピー代入演算子を削除
    CudaConvolutionManipulator(const CudaConvolutionManipulator&) = delete;
    CudaConvolutionManipulator& operator=(const CudaConvolutionManipulator&) = delete;

    void Convolution(CUImageND& input, CUImageND& output);
    void Deconvolution(CUImageND& input, CUImageND &output);
    void GetKernelImage(CUImageND& kerneloutput);
};