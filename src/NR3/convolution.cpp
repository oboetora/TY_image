#include <cmath>
#include "utility.h"
#include <limits>
#include "NR3/nr3.h"
#include "NR3/fourier.h"
#include "NR3/fourier_ndim.h"
#include "NR3/convolution.h"




// FFT畳み込み（周期畳み込み）
void fft_convolve(const VecDoub& data, const VecDoub& kernel, VecDoub& out) {
    int N = data.size();
    VecDoub a = data;
    VecDoub b = kernel;
    realft(a, 1);
    realft(b, 1);
    // 複素数乗算
    for (int i = 2; i < N; i += 2) {
        double ar = a[i], ai = a[i+1];
        double br = b[i], bi = b[i+1];
        a[i]   = ar * br - ai * bi;
        a[i+1] = ar * bi + ai * br;
    }
    a[0] *= b[0];
    a[1] *= b[1];
    realft(a, -1);
    // スケーリング
    for (int i = 0; i < N; ++i)
        out[i] = a[i] / (N/2.0);
}

// FFT逆畳み込み（周期逆畳み込み）
void fft_deconvolve(const VecDoub& data, const VecDoub& kernel, VecDoub& out, double epsilon) {
    int N = data.size();
    VecDoub a = data;
    VecDoub b = kernel;
    realft(a, 1);
    realft(b, 1);
    // 複素数除算
    for (int i = 2; i < N; i += 2) {
        double ar = a[i], ai = a[i+1];
        double br = b[i], bi = b[i+1];
        double mag2 = br*br + bi*bi;
        if (mag2 < epsilon) {
            a[i] = 0.0;
            a[i+1] = 0.0;
        } else {
            a[i]   = (ar * br + ai * bi) / mag2;
            a[i+1] = (ai * br - ar * bi) / mag2;
        }
    }
    if (std::abs(b[0]) < epsilon) a[0] = 0.0; else a[0] /= b[0];
    if (std::abs(b[1]) < epsilon) a[1] = 0.0; else a[1] /= b[1];
    realft(a, -1);
    // スケーリング
    for (int i = 0; i < N; ++i)
        out[i] = a[i] / (N/2.0);
}



// 2D FFT畳み込み・逆畳み込み
void fft_convolve2d(MatDoub& data, MatDoub& kernel, MatDoub& out) {
    int N1 = data.nrows(), N2 = data.ncols();
    MatDoub a = data;
    MatDoub b = kernel;
    VecDoub speq_a(2 * N2, 0.0), speq_b(2 * N2, 0.0);

    rlft3(a, speq_a, 1);
    rlft3(b, speq_b, 1);
    double no2 = N1*N2 / 2.0;

    // 複素数乗算（各周波数成分）
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            a[i][j] = a[i][j] * b[i][j] / no2;
    for (int k = 0; k < 2 * N2; ++k)
        speq_a[k] = speq_a[k] * speq_b[k] / no2;

    rlft3(a, speq_a, -1);

    // スケーリング
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            out[i][j] = a[i][j];
}

void fft_deconvolve2d(MatDoub& data, MatDoub& kernel, MatDoub& out, double epsilon) {
    int N1 = data.nrows(), N2 = data.ncols();
    MatDoub a = data;
    MatDoub b = kernel;
    VecDoub speq_a(2 * N2, 0.0), speq_b(2 * N2, 0.0);

    rlft3(a, speq_a, 1);
    rlft3(b, speq_b, 1);
    double no2 = N1*N2 / 2.0;
    // 複素数除算（各周波数成分）
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j) {
            double mag2 = b[i][j] * b[i][j];
            if (mag2 < epsilon)
                a[i][j] = 0.0;
            else
                a[i][j] = a[i][j] / b[i][j] / no2;
        }
    for (int k = 0; k < 2 * N2; ++k) {
        double mag2 = speq_b[k] * speq_b[k];
        if (mag2 < epsilon)
            speq_a[k] = 0.0;
        else
            speq_a[k] = speq_a[k] / speq_b[k] / no2;
    }

    rlft3(a, speq_a, -1);

    // スケーリング
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            out[i][j] = a[i][j];
}



// 3D FFT畳み込み・逆畳み込み
void fft_convolve3d(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out) {
    int N1 = data.dim3(), N2 = data.dim2(), N3 = data.dim1();
    Mat3DDoub a = data;
    Mat3DDoub b = kernel;
    MatDoub speq_a(N2, 2 * N3, 0.0), speq_b(N2, 2 * N3, 0.0);
    std::cout << &a[0][0][0] << std::endl;
    std::cout << &data[0][0][0] << std::endl;
    rlft3(a, speq_a, 1);
    rlft3(b, speq_b, 1);
    int no2 = N1 * N2 * N3 / 2;
    // 複素数乗算（各周波数成分）
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k)
                a[i][j][k] = a[i][j][k] * b[i][j][k]/no2;
    for (int j = 0; j < N2; ++j)
        for (int k = 0; k < 2 * N3; ++k)
            speq_a[j][k] = speq_a[j][k] * speq_b[j][k]/no2;

    rlft3(a, speq_a, -1);

    // スケーリング
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k)
                out[i][j][k] = a[i][j][k];

}

void fft_deconvolve3d(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon) {
    int N1 = data.dim3(), N2 = data.dim2(), N3 = data.dim1();
    Mat3DDoub a = data;
    Mat3DDoub b = kernel;
    MatDoub speq_a(N2, 2 * N3, 0.0), speq_b(N2, 2 * N3, 0.0);
    std::cout << "deconv " << &data[0][0][0] << std::endl;
    std::cout << &a[0][0][0] << std::endl;

    rlft3(a, speq_a, 1);


    rlft3(b, speq_b, 1);
    int no2 = N1 * N2 * N3 / 2;
    // 複素数除算（各周波数成分）
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k) {
                double mag2 = b[i][j][k] * b[i][j][k];
                if (mag2 < epsilon)
                    a[i][j][k] = 0.0;
                else
                    a[i][j][k] = a[i][j][k] / b[i][j][k] / no2;
            }

    for (int j = 0; j < N2; ++j)
        for (int k = 0; k < 2 * N3; ++k) {
            double mag2 = speq_b[j][k] * speq_b[j][k];
            if (mag2 < epsilon)
                speq_a[j][k] = 0.0;
            else
                speq_a[j][k] = speq_a[j][k] / speq_b[j][k] / no2;
        }

    rlft3(a, speq_a, -1);

    // スケーリング
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k)
                out[i][j][k] = a[i][j][k];

}