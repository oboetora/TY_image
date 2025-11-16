#include "FFT/CuFFTWrapper.h"
#include "FFT/CudaConvolutionManipulator.h"
#include "FFT/CUDAConvKernel.h"
#include <iostream>

CudaConvolutionManipulator::CudaConvolutionManipulator(float epsilon, float signalPower, const ImageND& kernel, const std::optional<ImageND>& noisePattern) :
    m_width(kernel.width),
    m_height(kernel.height),
    m_depth(kernel.depth),
    m_fftkernel(kernel.width, kernel.height, (kernel.depth)/2+1, true),
    m_fftdata(kernel.width, kernel.height, kernel.depth/2+1, true),
    m_epsilon(0.0),
    m_signalPower(0.0),
    m_fftWrapper(kernel.width, kernel.height, kernel.depth)
{
    m_fftnoisepattern.emplace(noisePattern->width,
                              noisePattern->height,
                              (noisePattern->depth)/2+1,
                              true);
    //CUImageNDを作成し、FFTを実行
    ImageND temp(kernel);
    CUImageND temp_kernel(&temp);
    m_fftWrapper.forwardFFT(temp_kernel,m_fftkernel);
    m_epsilon = epsilon;
    m_signalPower = signalPower;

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



    // 2. Perform forward FFT on the input image
    m_fftWrapper.forwardFFT(input, m_fftdata);
    std::cout << "ForawardFFT finish" << std::endl;

    // 3. Perform wiener deconvolution
    CUImageKernel::WienerDeconvolution(m_fftdata.getGpuComplexData(), m_fftkernel.getGpuComplexData(), m_fftnoisepattern->getGpuComplexData(), m_signalPower, m_epsilon, m_width, m_height, m_depth/2+1);
    // std::cout << "deconvolved" << std::endl;

    // 4. Perform inverse FFT to obtain the estimate image
    m_fftWrapper.inverseFFT(m_fftdata, output);
    std::cout << "inverseFFT finish" << std::endl;

    // 5. scale the inversed data
    output.scale(1.0f/(m_width*m_height*m_depth));
    std::cout << "Scaling finished" << std::endl;

    // 6. Clean up memory from device
}

void CudaConvolutionManipulator::GetKernelImage(CUImageND& kerneloutput){
    m_fftWrapper.inverseFFT(m_fftkernel, kerneloutput);
}