#pragma once
#include "Image/ImageND.h"
#include "NR3/nr3.h"
#include "NR3/convolution.h"

class NRMatrix {
public:
    // ImageND <-> MatDoub/Mat3DDoub 変換
    static MatDoub imageNDToMatDoub(const ImageND& img);
    static Mat3DDoub imageNDToMat3DDoub(const ImageND& img);
    static ImageND matDoubToImageND(const MatDoub& mat);
    static ImageND mat3DDoubToImageND(const Mat3DDoub& mat);

    // 2D畳み込み
    static ImageND convolve2D(const ImageND& img, const ImageND& kernel);
    static ImageND deconvolve2D(const ImageND& img, const ImageND& kernel);

    // 3D畳み込み
    static ImageND convolve3D(const ImageND& img, const ImageND& kernel);
    static ImageND deconvolve3D(const ImageND& img, const ImageND& kernel, double epsilon);

    static ImageND deconvolve3D_Winner(const ImageND& img, const ImageND& kernel, double epsilon, double gamma = 0.01);
    static ImageND deconvolve3D_Winner_SNModel(const ImageND& img, const ImageND& kernel, double epsilon, std::function<float(float)> model);
    static ImageND deconvolve3D_Winner_NoiseImage(const ImageND& img, const ImageND& kernel, double epsilon, const ImageND& noiseImage, double signalSpectol);
    static ImageND deconvolve3D_Winner_NoiseImage(const ImageND& img, Mat3DDoub& FFT_kernel, double epsilon, Mat3DDoub& FFT_noiseImage, double signalSpectol);
    static ImageND deconvolve3D_Winner_NoiseImage_pocketfft(const ImageND& img, const ImageND& kernel, double epsilon, const ImageND& noiseImage, double signalSpectol);

    // フーリエ解析
    static ImageND fft2D(const ImageND& img);
    static ImageND ifft2D(const ImageND& spectrum);
    static ImageND fft3D(const ImageND& img);
    static ImageND ifft3D(const ImageND& spectrum);
};

