#include <cmath>
#include "utility.h"
#include <limits>
#include "NR3/nr3.h"
#include "NR3/fourier.h"
#include "NR3/fourier_ndim.h"
#include "NR3/convolution.h"
#include <functional>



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
    Int N1 = data.dim3();
    Int N2 = data.dim2();
    Int N3 = data.dim1();

    // データとカーネルのコピー (元のデータを保護)
    Mat3DDoub a(N1, N2, N3);
    Mat3DDoub b(N1, N2, N3);
    a = data;  // コピー
    b = kernel; // コピー

    MatDoub speq_a(N2, 2 * N3, 0.0);  // スペクトルデータ格納用
    MatDoub speq_b(N2, 2 * N3, 0.0);

    rlft3(a, speq_a, 1); // Forward transform of data
    rlft3(b, speq_b, 1); // Forward transform of kernel


    // 複素数除算
    for (Int i = 0; i < N1; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N3; k += 2) {  // kは偶数インデックスのみ処理
                Doub mag2 = b[i][j][k] * b[i][j][k] + b[i][j][k + 1] * b[i][j][k + 1];
                if (mag2 < epsilon) {
                    a[i][j][k] = 0.0;
                    a[i][j][k + 1] = 0.0;
                } else {
                    Doub a_real = a[i][j][k];
                    Doub a_imag = a[i][j][k + 1];
                    Doub b_real = b[i][j][k];
                    Doub b_imag = b[i][j][k + 1];

                    a[i][j][k] = (a_real * b_real + a_imag * b_imag) / mag2;
                    a[i][j][k + 1] = (a_imag * b_real - a_real * b_imag) / mag2;
                }
            }
        }
    }


    rlft3(a, speq_a, -1); // Inverse transform

    // スケーリング
    Doub scale = 1.0 / (N1 * N2 * N3);
    for (Int i = 0; i < N1; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N3; ++k) {
                out[i][j][k] = a[i][j][k] * scale;
            }
        }
    }
}

void fft_deconvolve3d_Winner(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon, double gamma) {
    Int N1 = data.dim3();
    Int N2 = data.dim2();
    Int N3 = data.dim1();

    // データとカーネルのコピー (元のデータを保護)
    Mat3DDoub a(N1, N2, N3);
    Mat3DDoub b(N1, N2, N3);
    a = data;  // コピー
    b = kernel; // コピー

    MatDoub speq_a(N2, 2 * N3, 0.0);  // スペクトルデータ格納用
    MatDoub speq_b(N2, 2 * N3, 0.0);

    rlft3(a, speq_a, 1); // Forward transform of data
    rlft3(b, speq_b, 1); // Forward transform of kernel


    // 複素数除算
    for (Int i = 0; i < N1; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N3; k += 2) {  // kは偶数インデックスのみ処理
                Doub mag2 = b[i][j][k] * b[i][j][k] + b[i][j][k + 1] * b[i][j][k + 1] + gamma;
                if (mag2 < epsilon) {
                    a[i][j][k] = 0.0;
                    a[i][j][k + 1] = 0.0;
                } else {
                    Doub a_real = a[i][j][k];
                    Doub a_imag = a[i][j][k + 1];
                    Doub b_real = b[i][j][k];
                    Doub b_imag = b[i][j][k + 1];

                    a[i][j][k] = (a_real * b_real + a_imag * b_imag) / mag2;
                    a[i][j][k + 1] = (a_imag * b_real - a_real * b_imag) / mag2;
                }
            }
        }
    }


    rlft3(a, speq_a, -1); // Inverse transform

    // スケーリング
    Doub scale = 1.0 / (N1 * N2 * N3);
    for (Int i = 0; i < N1; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N3; ++k) {
                out[i][j][k] = a[i][j][k] * scale;
            }
        }
    }
}

void fft_deconvolve3d_Winner_SNModel(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon, std::function<float(float)> model){
    Int N1 = data.dim3();
    Int N2 = data.dim2();
    Int N3 = data.dim1();

    // データとカーネルのコピー (元のデータを保護)
    Mat3DDoub a(N1, N2, N3);
    Mat3DDoub b(N1, N2, N3);
    a = data;  // コピー
    b = kernel; // コピー

    MatDoub speq_a(N2, 2 * N3, 0.0);  // スペクトルデータ格納用
    MatDoub speq_b(N2, 2 * N3, 0.0);

    rlft3(a, speq_a, 1); // Forward transform of data
    rlft3(b, speq_b, 1); // Forward transform of kernel


    // 複素数除算
    for (Int i = 0; i < N1; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N3; k += 2) {  // kは偶数インデックスのみ処理
                Doub mag2 = b[i][j][k] * b[i][j][k] + b[i][j][k + 1] * b[i][j][k + 1];
                if (mag2 < epsilon) {
                    a[i][j][k] = 0.0;
                    a[i][j][k + 1] = 0.0;
                } else {
                    Doub a_real = a[i][j][k];
                    Doub a_imag = a[i][j][k + 1];
                    Doub b_real = b[i][j][k];
                    Doub b_imag = b[i][j][k + 1];

                    // ノイズモデルに基づく調整
                    float sn_ratio = model(std::sqrt(mag2));
                    mag2 += sn_ratio; // ノイズ比を加える

                    a[i][j][k] = (a_real * b_real + a_imag * b_imag) / mag2;
                    a[i][j][k + 1] = (a_imag * b_real - a_real * b_imag) / mag2;
                }
            }
        }
    }


    rlft3(a, speq_a, -1); // Inverse transform

    // スケーリング
    Doub scale = 1.0 / (N1 * N2 * N3);
    for (Int i = 0; i < N1; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N3; ++k) {
                out[i][j][k] = a[i][j][k] * scale;
            }
        }
    }
}



void fft_deconvolve3d_Winner_NoiseImage(Mat3DDoub& data, Mat3DDoub& kernel, Mat3DDoub& out, double epsilon, Mat3DDoub& noiseImage, double signalSpectol){
    Int N1 = data.dim3();
    Int N2 = data.dim2();
    Int N3 = data.dim1();
    std::cout << "N1:" << N1 << " N2:" << N2 << " N3:" << N3 << std::endl;
    // データとカーネルのコピー (元のデータを保護)
    Mat3DDoub a(N1, N2, N3);
    Mat3DDoub b(N1, N2, N3);
    Mat3DDoub c(N1, N2, N3);
    a = data;  // コピー
    b = kernel; // コピー
    c = noiseImage; // コピー

    MatDoub speq_a(N3, 2 * N2, 0.0);  // スペクトルデータ格納用
    MatDoub speq_b(N3, 2 * N2, 0.0);
    MatDoub speq_c(N3, 2 * N2, 0.0);

    std::cout << "speq_rows:" << speq_a.nrows() << " speq_cols:" << speq_a.ncols() << std::endl;
    if(speq_a.nrows() != data.dim1() || speq_a.ncols() != 2 * data.dim2()){
        std::cout << "Data size is not correct" << std::endl;
        std::cout << "speq_rows:" << speq_a.nrows() << "!=data.dim1 = N3:" << data.dim1() << std::endl;
        std::cout << "or" << std::endl;
        std::cout << "speq_cols:" << speq_b.ncols() << "!=data.dim2*2 = N2*2:" << 2*data.dim2() << std::endl;
        return;
    }
    std::cout << "FFT on going..." << std::endl;
    rlft3(a, speq_a, 1); // Forward transform of data
    std::cout << "data FFT complete" << std::endl;
    rlft3(b, speq_b, 1); // Forward transform of kernel
    std::cout << "kernel FFT complete" << std::endl;
    rlft3(c, speq_c, 1); // Forward transform of noise image
    std::cout << "noise image FFT complete" << std::endl;


    // 複素数除算
    for (Int i = 0; i < N3; ++i) {
        std::cout << "caoculation slice: " << i << std::endl;
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1; k += 2) {  // kは偶数インデックスのみ処理
                Doub mag2 = b[i][j][k] * b[i][j][k] + b[i][j][k + 1] * b[i][j][k + 1];
                Doub noise_mag2 = c[i][j][k] * c[i][j][k] + c[i][j][k + 1] * c[i][j][k + 1];
                Doub noise_rate = noise_mag2 / signalSpectol;
                mag2 += noise_rate; // ノイズスペクトルを加える
                if (mag2 < epsilon) {
                    a[i][j][k] = 0.0;
                    a[i][j][k + 1] = 0.0;
                } else {
                    Doub a_real = a[i][j][k];
                    Doub a_imag = a[i][j][k + 1];
                    Doub b_real = b[i][j][k];
                    Doub b_imag = b[i][j][k + 1];


                    a[i][j][k] = (a_real * b_real + a_imag * b_imag) / mag2;
                    a[i][j][k + 1] = (a_imag * b_real - a_real * b_imag) / mag2;
                }
            }
        }
    }


    rlft3(a, speq_a, -1); // Inverse transform

    // スケーリング
    Doub scale = 1.0 / (N1 * N2 * N3);
    for (Int i = 0; i < N3; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1; ++k) {
                out[i][j][k] = a[i][j][k] * scale;
            }
        }
    }
}

void fft_deconvolve3d_Winner_NoiseImage_FFTKernel(Mat3DDoub& data, Mat3DDoub& FFT_kernel, Mat3DDoub& out, double epsilon, Mat3DDoub& FFT_noiseImage, double signalSpectol){
    Int N1 = data.dim3();
    Int N2 = data.dim2();
    Int N3 = data.dim1();
    std::cout << "N1:" << N1 << " N2:" << N2 << " N3:" << N3 << std::endl;
    // データとカーネルのコピー (元のデータを保護)
    Mat3DDoub a(N1, N2, N3);
    Mat3DDoub b(N1, N2, N3);
    Mat3DDoub c(N1, N2, N3);
    a = data;  // コピー
    b = FFT_kernel; // コピー
    c = FFT_noiseImage; // コピー

    MatDoub speq_a(N3, 2 * N2, 0.0);  // スペクトルデータ格納用

    std::cout << "speq_rows:" << speq_a.nrows() << " speq_cols:" << speq_a.ncols() << std::endl;
    if(speq_a.nrows() != data.dim1() || speq_a.ncols() != 2 * data.dim2()){
        std::cout << "Data size is not correct" << std::endl;
        std::cout << "speq_rows:" << speq_a.nrows() << "!=data.dim1 = N3:" << data.dim1() << std::endl;
        std::cout << "or" << std::endl;
        std::cout << "speq_cols:" << speq_a.ncols() << "!=data.dim2*2 = N2*2:" << 2*data.dim2() << std::endl;
        return;
    }
    std::cout << "FFT on going..." << std::endl;
    rlft3(a, speq_a, 1); // Forward transform of data
    std::cout << "data FFT complete" << std::endl;


    // 複素数除算
    for (Int i = 0; i < N3; ++i) {
        std::cout << "caoculation slice: " << i << std::endl;
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1; k += 2) {  // kは偶数インデックスのみ処理
                Doub mag2 = b[i][j][k] * b[i][j][k] + b[i][j][k + 1] * b[i][j][k + 1];
                Doub noise_mag2 = c[i][j][k] * c[i][j][k] + c[i][j][k + 1] * c[i][j][k + 1];
                Doub noise_rate = noise_mag2 / signalSpectol;
                mag2 += noise_rate; // ノイズスペクトルを加える
                if (mag2 < epsilon) {
                    a[i][j][k] = 0.0;
                    a[i][j][k + 1] = 0.0;
                } else {
                    Doub a_real = a[i][j][k];
                    Doub a_imag = a[i][j][k + 1];
                    Doub b_real = b[i][j][k];
                    Doub b_imag = b[i][j][k + 1];


                    a[i][j][k] = (a_real * b_real + a_imag * b_imag) / mag2;
                    a[i][j][k + 1] = (a_imag * b_real - a_real * b_imag) / mag2;
                }
            }
        }
    }


    rlft3(a, speq_a, -1); // Inverse transform

    // スケーリング
    Doub scale = 1.0 / (N1 * N2 * N3);
    for (Int i = 0; i < N3; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1; ++k) {
                out[i][j][k] = a[i][j][k] * scale;
            }
        }
    }
}