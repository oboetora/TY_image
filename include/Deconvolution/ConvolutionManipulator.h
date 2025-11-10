#pragma once
#include "Image/ImageND.h"
#include "Complex3DArray.h"

namespace NR3 {

class ConvolutionManipulator {
private:
    int width;
    int height;
    int depth;
    ImageND m_kernel;
    ImageND m_noise;
    
public:
    ConvolutionManipulator() : m_kernel(1,1,1), m_noise(1,1,1) {}
    ~ConvolutionManipulator() {}
    
    void fft_r2c(const ImageND& input, Complex3DArray<double>& output);
    void ifft_c2r(const Complex3DArray<double>& input, ImageND& output);
    void SetKernel(ImageND& kernel);
    void SetNoize(ImageND& Noise);
    void Convolution(ImageND& input);
    void Deconvolution(ImageND& output);
};

} // namespace NR3