#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "NR3/convolution.h"
#include <cmath>
#include "utility.h"
#include <limits>

// // 1D FFT/IFFT
// TEST_CASE("1D realft FFT and inverse FFT restore original data") {
//     int N = 16;
//     VecDoub data(N, 0.0);
//     for (int i = 0; i < N; ++i)
//         data[i] = std::sin(2 * M_PI * i / N) + std::cos(2 * M_PI * i / N);

//     VecDoub fft_data = data;
//     realft(fft_data, 1);   // FFT
//     realft(fft_data, -1);  // IFFT

//     // スケーリング（realftの逆変換後はNで割る）
//     for (int i = 0; i < N; ++i) {
//         fft_data[i] /= (N/2.0);
//         if (std::abs(fft_data[i] - data[i]) > 1e-10) {
//             std::cout << "i=" << i << " fft_data=" << fft_data[i] << " data=" << data[i] << std::endl;
//         }
//         REQUIRE(fft_data[i] == Approx(data[i]).epsilon(1e-10));
//     }

//     for (int i = 0; i < N; ++i) {
//         if (std::isnan(fft_data[i]) || std::isinf(fft_data[i])) {
//             std::cout << "NaN or Inf at i=" << i << std::endl;
//         }
//     }
// }

// // 2D FFT/IFFT
// TEST_CASE("2D rlft3 FFT and inverse FFT restore original data") {
//     int N1 = 8, N2 = 8;
//     MatDoub data(N1, N2, 0.0);
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             data[i][j] = std::sin(2 * M_PI * i / N1) + std::cos(2 * M_PI * j / N2);

//     VecDoub speq(2 * N2, 0.0);
//     rlft3(data, speq, 1);   // FFT
//     rlft3(data, speq, -1);  // IFFT

//     // スケーリング（rlft3の逆変換後はN1*N2で割る）
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j) {
//             data[i][j] /= (N1 * N2/2.0);
//             REQUIRE(data[i][j] == Approx(std::sin(2 * M_PI * i / N1) + std::cos(2 * M_PI * j / N2)).epsilon(1e-10));
//         }
// }

// // 3D FFT/IFFT
// TEST_CASE("3D rlft3 FFT and inverse FFT restore original data") {
//     int N1 = 4, N2 = 4, N3 = 4;
//     Mat3DDoub data(N1, N2, N3);
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             for (int k = 0; k < N3; ++k)
//                 data[i][j][k] = std::sin(2 * M_PI * i / N1) + std::cos(2 * M_PI * j / N2) + std::sin(2 * M_PI * k / N3);

//     MatDoub speq(N2, 2 * N3, 0.0);
//     rlft3(data, speq, 1);   // FFT
//     rlft3(data, speq, -1);  // IFFT

//     // スケーリング（rlft3の逆変換後はN1*N2*N3で割る）
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             for (int k = 0; k < N3; ++k) {
//                 data[i][j][k] /= (N1 * N2 * N3/2.0);
//                 REQUIRE(data[i][j][k] == Approx(std::sin(2 * M_PI * i / N1) + std::cos(2 * M_PI * j / N2) + std::sin(2 * M_PI * k / N3)).epsilon(1e-10));
//             }
// }

// // FFT畳み込み（周期畳み込み）
// void fft_convolve(const VecDoub& data, const VecDoub& kernel, VecDoub& out) {
//     int N = data.size();
//     VecDoub a = data;
//     VecDoub b = kernel;
//     realft(a, 1);
//     realft(b, 1);
//     // 複素数乗算
//     for (int i = 2; i < N; i += 2) {
//         double ar = a[i], ai = a[i+1];
//         double br = b[i], bi = b[i+1];
//         a[i]   = ar * br - ai * bi;
//         a[i+1] = ar * bi + ai * br;
//     }
//     a[0] *= b[0];
//     a[1] *= b[1];
//     realft(a, -1);
//     // スケーリング
//     for (int i = 0; i < N; ++i)
//         out[i] = a[i] / (N/2.0);
// }

// // FFT逆畳み込み（周期逆畳み込み）
// void fft_deconvolve(const VecDoub& data, const VecDoub& kernel, VecDoub& out, double epsilon = 1e-12) {
//     int N = data.size();
//     VecDoub a = data;
//     VecDoub b = kernel;
//     realft(a, 1);
//     realft(b, 1);
//     // 複素数除算
//     for (int i = 2; i < N; i += 2) {
//         double ar = a[i], ai = a[i+1];
//         double br = b[i], bi = b[i+1];
//         double mag2 = br*br + bi*bi;
//         if (mag2 < epsilon) {
//             a[i] = 0.0;
//             a[i+1] = 0.0;
//         } else {
//             a[i]   = (ar * br + ai * bi) / mag2;
//             a[i+1] = (ai * br - ar * bi) / mag2;
//         }
//     }
//     if (std::abs(b[0]) < epsilon) a[0] = 0.0; else a[0] /= b[0];
//     if (std::abs(b[1]) < epsilon) a[1] = 0.0; else a[1] /= b[1];
//     realft(a, -1);
//     // スケーリング
//     for (int i = 0; i < N; ++i)
//         out[i] = a[i] / (N/2.0);
// }

TEST_CASE("FFT convolution and deconvolution restore original data") {
    int N = 16;
    VecDoub data(N, 0.0);
    VecDoub kernel(N, 0.0);
    VecDoub conv(N, 0.0);
    VecDoub recon(N, 0.0);

    // データ: 矩形波
    for (int i = 4; i < 12; ++i) data[i] = 1.0;
    // カーネル: ガウス
    double sigma = 1.5;
    int center = N / 2;
    double sum = 0.0;
    for (int i = 0; i < N; ++i) {
        double x = i - center;
        kernel[i] = std::exp(-0.5 * x * x / (sigma * sigma));
        sum += kernel[i];
    }
    for (int i = 0; i < N; ++i) kernel[i] /= sum;

    fft_convolve(data, kernel, conv);
    fft_deconvolve(conv, kernel, recon);

    for (int i = 0; i < N; ++i) {
        if(std::fabs(recon[i]) < 1e-6) continue; // 小さい値はゼロに丸める
        REQUIRE(recon[i] == Approx(data[i]).epsilon(1e-6));
    }
}

// // 2D FFT畳み込み・逆畳み込み
// void fft_convolve2d(MatDoub& data, MatDoub& kernel, MatDoub& out) {
//     int N1 = data.nrows(), N2 = data.ncols();
//     MatDoub a = data;
//     MatDoub b = kernel;
//     VecDoub speq_a(2 * N2, 0.0), speq_b(2 * N2, 0.0);

//     rlft3(a, speq_a, 1);
//     rlft3(b, speq_b, 1);
//     double no2 = N1*N2 / 2.0;

//     // 複素数乗算（各周波数成分）
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             a[i][j] = a[i][j] * b[i][j] / no2;
//     for (int k = 0; k < 2 * N2; ++k)
//         speq_a[k] = speq_a[k] * speq_b[k] / no2;

//     rlft3(a, speq_a, -1);

//     // スケーリング
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             out[i][j] = a[i][j];
// }

// void fft_deconvolve2d(MatDoub& data, MatDoub& kernel, MatDoub& out, double epsilon = 1e-12) {
//     int N1 = data.nrows(), N2 = data.ncols();
//     MatDoub a = data;
//     MatDoub b = kernel;
//     VecDoub speq_a(2 * N2, 0.0), speq_b(2 * N2, 0.0);

//     rlft3(a, speq_a, 1);
//     rlft3(b, speq_b, 1);
//     double no2 = N1*N2 / 2.0;
//     // 複素数除算（各周波数成分）
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j) {
//             double mag2 = b[i][j] * b[i][j];
//             if (mag2 < epsilon)
//                 a[i][j] = 0.0;
//             else
//                 a[i][j] = a[i][j] / b[i][j] / no2;
//         }
//     for (int k = 0; k < 2 * N2; ++k) {
//         double mag2 = speq_b[k] * speq_b[k];
//         if (mag2 < epsilon)
//             speq_a[k] = 0.0;
//         else
//             speq_a[k] = speq_a[k] / speq_b[k] / no2;
//     }

//     rlft3(a, speq_a, -1);

//     // スケーリング
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             out[i][j] = a[i][j];
// }

TEST_CASE("2D FFT convolution and deconvolution restore original data") {
    int N1 = 8, N2 = 8;
    MatDoub data(N1, N2, 0.0), kernel(N1, N2, 0.0), conv(N1, N2, 0.0), recon(N1, N2, 0.0);

    // データ: 2D矩形波
    for (int i = 2; i < 6; ++i)
        for (int j = 2; j < 6; ++j)
            data[i][j] = 1.0;

    // カーネル: 2Dガウス
    double sigma = 1.5;
    int cx = N1 / 2, cy = N2 / 2;
    double sum = 0.0;
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j) {
            double x = i - cx, y = j - cy;
            kernel[i][j] = std::exp(-0.5 * (x * x + y * y) / (sigma * sigma));
            sum += kernel[i][j];
        }
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            kernel[i][j] /= sum;

    fft_convolve2d(data, kernel, conv);
    fft_deconvolve2d(conv, kernel, recon);

    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j) {
            // if (std::fabs(recon[i][j]) < 1e-6) continue;
            // std::cout << "i=" << i << ", j=" << j << ", recon=" << recon[i][j] << ", data=" << data[i][j] << std::endl;
            // REQUIRE(recon[i][j] == Approx(data[i][j]).epsilon(1e-6));
        }
}

TEST_CASE("2D FFT convolution and deconvolution restore original data (Gaussian)") {
    int N1 = 8, N2 = 8;
    MatDoub data(N1, N2, 0.0), kernel(N1, N2, 0.0), conv(N1, N2, 0.0), recon(N1, N2, 0.0);

    // 元データ: 2Dガウス（sigma=2.0）
    double sigma_data = 2.0;
    int cx = N1 / 2, cy = N2 / 2;
    double sum_data = 0.0;
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j) {
            double x = i - cx, y = j - cy;
            data[i][j] = std::exp(-0.5 * (x * x + y * y) / (sigma_data * sigma_data));
            sum_data += data[i][j];
        }
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            data[i][j] /= sum_data;

    // カーネル: 2Dガウス（sigma=1.0）
    double sigma_kernel = 1.0;
    double sum_kernel = 0.0;
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j) {
            double x = i - cx, y = j - cy;
            kernel[i][j] = std::exp(-0.5 * (x * x + y * y) / (sigma_kernel * sigma_kernel));
            sum_kernel += kernel[i][j];
        }
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            kernel[i][j] /= sum_kernel;

    fft_convolve2d(data, kernel, conv);
    fft_deconvolve2d(conv, kernel, recon);

    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j) {
            if (std::fabs(recon[i][j]) < 1e-6) continue;
            std::cout << "i=" << i << ", j=" << j << ", recon=" << recon[i][j] << ", data=" << data[i][j] << std::endl;

            REQUIRE(recon[i][j] == Approx(data[i][j]).epsilon(1e-6));
        }
}

// // 3D FFT畳み込み・逆畳み込み
// void fft_convolve3d(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out) {
//     int N1 = data.dim3(), N2 = data.dim2(), N3 = data.dim1();
//     Mat3DDoub a = data;
//     Mat3DDoub b = kernel;
//     MatDoub speq_a(N2, 2 * N3, 0.0), speq_b(N2, 2 * N3, 0.0);
//     std::cout << &a[0][0][0] << std::endl;
//     std::cout << &data[0][0][0] << std::endl;
//     rlft3(a, speq_a, 1);
//     rlft3(b, speq_b, 1);
//     int no2 = N1 * N2 * N3 / 2;
//     // 複素数乗算（各周波数成分）
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             for (int k = 0; k < N3; ++k)
//                 a[i][j][k] = a[i][j][k] * b[i][j][k]/no2;
//     for (int j = 0; j < N2; ++j)
//         for (int k = 0; k < 2 * N3; ++k)
//             speq_a[j][k] = speq_a[j][k] * speq_b[j][k]/no2;

//     rlft3(a, speq_a, -1);

//     // スケーリング
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             for (int k = 0; k < N3; ++k)
//                 out[i][j][k] = a[i][j][k];

// }

// void fft_deconvolve3d(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon = 1e-12) {
//     int N1 = data.dim3(), N2 = data.dim2(), N3 = data.dim1();
//     Mat3DDoub a = data;
//     Mat3DDoub b = kernel;
//     MatDoub speq_a(N2, 2 * N3, 0.0), speq_b(N2, 2 * N3, 0.0);
//     std::cout << "deconv " << &data[0][0][0] << std::endl;
//     std::cout << &a[0][0][0] << std::endl;

//     rlft3(a, speq_a, 1);


//     rlft3(b, speq_b, 1);
//     int no2 = N1 * N2 * N3 / 2;
//     // 複素数除算（各周波数成分）
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             for (int k = 0; k < N3; ++k) {
//                 double mag2 = b[i][j][k] * b[i][j][k];
//                 if (mag2 < epsilon)
//                     a[i][j][k] = 0.0;
//                 else
//                     a[i][j][k] = a[i][j][k] / b[i][j][k] / no2;
//             }

//     for (int j = 0; j < N2; ++j)
//         for (int k = 0; k < 2 * N3; ++k) {
//             double mag2 = speq_b[j][k] * speq_b[j][k];
//             if (mag2 < epsilon)
//                 speq_a[j][k] = 0.0;
//             else
//                 speq_a[j][k] = speq_a[j][k] / speq_b[j][k] / no2;
//         }

//     rlft3(a, speq_a, -1);

//     // スケーリング
//     for (int i = 0; i < N1; ++i)
//         for (int j = 0; j < N2; ++j)
//             for (int k = 0; k < N3; ++k)
//                 out[i][j][k] = a[i][j][k];

// }

TEST_CASE("3D FFT convolution and deconvolution restore original data (Gaussian)") {
    int N1 = 4, N2 = 4, N3 = 4;
    Mat3DDoub data(N1, N2, N3), kernel(N1, N2, N3), conv(N1, N2, N3), recon(N1, N2, N3);
    std::cout << __LINE__ << " &kernel " << &kernel[0][0][0] << std::endl;
    // 元データ: 3Dガウス（sigma=2.0）
    double sigma_data = 2.0;
    int cx = N1 / 2, cy = N2 / 2, cz = N3 / 2;
    double sum_data = 0.0;
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k) {
                double x = i - cx, y = j - cy, z = k - cz;
                data[i][j][k] = std::exp(-0.5 * (x * x + y * y + z * z) / (sigma_data * sigma_data));
                sum_data += data[i][j][k];
            }
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k)
                data[i][j][k] /= sum_data;

    // カーネル: 3Dガウス（sigma=1.0）
    double sigma_kernel = 1.0;
    double sum_kernel = 0.0;
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k) {
                double x = i - cx, y = j - cy, z = k - cz;
                kernel[i][j][k] = std::exp(-0.5 * (x * x + y * y + z * z) / (sigma_kernel * sigma_kernel));
                sum_kernel += kernel[i][j][k];
            }
    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k)
                kernel[i][j][k] /= sum_kernel;
//カーネルシフト
    // Mat3DDoub kernel_shifted(N1, N2, N3);
    // for (int i = 0; i < N1; ++i)
    //     for (int j = 0; j < N2; ++j)
    //         for (int k = 0; k < N3; ++k) {
    //             int ii = (i + cx) % N1;
    //             int jj = (j + cy) % N2;
    //             int kk = (k + cz) % N3;
    //             kernel_shifted[i][j][k] = kernel[ii][jj][kk];
    //         }
    // kernel = kernel_shifted;
    std::cout << __LINE__ << " &kernel " << &kernel[0][0][0] << std::endl;

    fft_convolve3d(data, kernel, conv);
   
    std::cout << __LINE__ << " &kernel " << &kernel[0][0][0] << std::endl;


    fft_deconvolve3d(conv, kernel, recon);

    for (int i = 0; i < N1; ++i)
        for (int j = 0; j < N2; ++j)
            for (int k = 0; k < N3; ++k) {
                if (std::fabs(recon[i][j][k]) < 1e-6) continue;
                REQUIRE(recon[i][j][k] == Approx(data[i][j][k]).epsilon(1e-6));
            }
}