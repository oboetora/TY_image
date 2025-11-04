#pragma once

#include <cmath>
#include "utility.h"
#include <limits>
#include "NR3/nr3.h"
#include "NR3/fourier.h"
#include "NR3/fourier_ndim.h"
#include "functional"




// FFT畳み込み（周期畳み込み）
void fft_convolve(const VecDoub& data, const VecDoub& kernel, VecDoub& out);

// FFT逆畳み込み（周期逆畳み込み）
void fft_deconvolve(const VecDoub& data, const VecDoub& kernel, VecDoub& out, double epsilon = 1e-12);



// 2D FFT畳み込み・逆畳み込み
void fft_convolve2d(MatDoub& data, MatDoub& kernel, MatDoub& out);
void fft_deconvolve2d(MatDoub& data, MatDoub& kernel, MatDoub& out, double epsilon = 1e-12);

void forward_fft3d_pocketfft(
    const Mat3DDoub& data,
    NRMat3d<Complex>& fft_data  // 結果を格納する行列（事前準備が必要）
);

void inverse_fft3d_pocketfft(
    const NRMat3d<Complex>& fft_data,
    Mat3DDoub& out  // 結果を格納する行列（事前準備が必要）
);

// 3D FFT畳み込み・逆畳み込み
void fft_convolve3d(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out);

void fft_deconvolve3d(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon = 1e-3);
void fft_deconvolve3d_Winner(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon, double gamma);

void fft_deconvolve3d_Winner_SNModel(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon, std::function<float(float)> model);

void fft_deconvolve3d_Winner_NoiseImage(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon, Mat3DDoub& noiseImage, double signalSpectol);

void fft_deconvolve3d_Winner_NoiseImage_FFTKernel(Mat3DDoub& data, Mat3DDoub& FFT_kernel, Mat3DDoub& out, double epsilon, Mat3DDoub& FFT_noiseImage, double signalSpectol);

void fft_deconvolve3d_Winner_NoiseImage_pocketfft(const Mat3DDoub& data, const Mat3DDoub& kernel, const Mat3DDoub& noiseImage, Mat3DDoub& out, double epsilon, double signalSpectol);

void fft_deconvolve3d_Winner_NoiseImage_pocketfft_outputFFT(
    const Mat3DDoub& data,
    const Mat3DDoub& kernel,
    const Mat3DDoub& noiseImage,
    Mat3DDoub& out,
    double epsilon,
    double signalSpectol,
    NRMat3d<Complex>& fft_data,
    NRMat3d<Complex>& fft_kernel,
    NRMat3d<Complex>& fft_noise
);