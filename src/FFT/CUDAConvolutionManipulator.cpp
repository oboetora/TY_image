#include "FFT/CuFFTWrapper.h"
#include "FFT/CudaConvolutionManipulator.h"
#include "FFT/CUDAConvKernel.h"
#include <iostream>

CudaConvolutionManipulator::CudaConvolutionManipulator(const ImageND& kernel, const std::optional<ImageND>& noisePattern) :
    m_width(kernel.width),
    m_height(kernel.height),
    m_depth(kernel.depth),
    m_fftkernel(kernel.width, kernel.height, kernel.depth, true),
    
    m_fftWrapper()
{
    m_fftnoisepattern.emplace(noisePattern->width,
                              noisePattern->height,
                              noisePattern->depth,
                              true);
    //CUImageNDを作成し、FFTを実行
    ImageND temp(kernel);
    CUImageND temp_kernel(&temp);
    m_fftWrapper.forwardFFT(temp_kernel,m_fftkernel);

    if (noisePattern.has_value()) {
        //ノイズパターンが存在する場合、CUDAに転送しFFTを実行
        ImageND noise = noisePattern.value();
        CUImageND cuNoise(&noise);
        m_fftWrapper.forwardFFT(cuNoise,*m_fftnoisepattern);
    }

}

void CudaConvolutionManipulator::Convolution(CUImageND& input, CUImageND& output) {
    if(input.getW() != m_width || input.getH() != m_height || input.getD() != m_depth) {
        throw std::invalid_argument("Input image dimensions do not match kernel dimensions");
    }
    if(output.getW() != m_width || output.getH() != m_height || output.getD() != m_depth) {
        throw std::invalid_argument("Output image dimensions do not match kernel dimensions");
    }
    std::cout << "This convolution is not implemented yet :)" << std::endl;
    // 1. Forward FFT
    CUImageND temp_input(input.getW(), input.getH(), input.getD(), true);
    m_fftWrapper.forwardFFT(input,temp_input);

    // 2. 畳み込み
    //TODO

    // 3. Inverse FFT
    m_fftWrapper.inverseFFT(temp_input,output);

    output.scale(1.0f/m_width*m_height*m_depth);
    // 4. ホストにコピー
    //TODO
}

void CudaConvolutionManipulator::Deconvolution(CUImageND& input, CUImageND& output) {
    if (input.getW() != m_width || input.getH() != m_height || input.getD() != m_depth) {
        throw std::invalid_argument("Input image dimensions do not match kernel dimensions");
    }
    if (output.getW() != m_width || output.getH() != m_height || output.getD() != m_depth) {
        throw std::invalid_argument("Output image dimensions do not match kernel dimensions");
    }

    float epsilon = 1e-6f; // Regularization parameter
    float signalPower = 1.0f; // Example value, should be estimated from data

    // 1. GPU memory allocation and data transfer
    CUImageND deconv_temp(m_width, m_height, m_depth, false);
    CUImageND input_fft_temp(m_width,m_height,m_depth, true);
   
    // 2. Perform forward FFT on the input image
    m_fftWrapper.forwardFFT(input, input_fft_temp);

    // 3. Perform wiener deconvolution
    CUImageKernel::WienerDeconvolution(input_fft_temp.getGpuComplexData(), m_fftkernel.getGpuComplexData(), m_fftnoisepattern->getGpuComplexData(), signalPower, epsilon, m_width, m_height, m_depth);

    // 4. Perform inverse FFT to obtain the estimate image
    m_fftWrapper.inverseFFT(input_fft_temp, output);

    // 5. scale the inversed data
    output.scale(1.0f/(m_width*m_height*m_depth));

    // 6. Clean up memory from device
}