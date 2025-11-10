#include <cmath>
#include "utility.h"
#include <limits>
#include "NR3/nr3.h"
#include "NR3/fourier.h"
#include "NR3/fourier_ndim.h"
#include "NR3/convolution.h"
#include <functional>
#include <complex>
#include "pocketfft_hdronly.h"


typedef std::complex<double> Complex;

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

void forward_fft3d_pocketfft(
    const Mat3DDoub& data,
    NRMat3d<Complex>& fft_data  // 結果を格納する行列（事前準備が必要）
) {
    // 1. 次元と形状の設定
    Int N3 = data.dim1(); // z軸
    Int N2 = data.dim2(); // y軸
    Int N1 = data.dim3(); // x軸 (最も速く変わる次元)
    Int N1_complex = N1 / 2 + 1;

    // pocketfft用の形状
    pocketfft::shape_t shape = { (size_t)N3, (size_t)N2, (size_t)N1 };
    pocketfft::shape_t axes = { 0, 1, 2 }; // 3次元すべてを変換

    // 2. ストライドの計算
    pocketfft::stride_t stride_real = {
        (size_t)(N2 * N1 * sizeof(Doub)),
        (size_t)(N1 * sizeof(Doub)),
        sizeof(Doub)
    };
    pocketfft::stride_t stride_complex = {
        (size_t)(N2 * N1_complex * sizeof(Complex)),
        (size_t)(N1_complex * sizeof(Complex)),
        sizeof(Complex)
    };

    // 3. 順方向FFT (r2c: Real to Complex)
    pocketfft::r2c(shape, stride_real, stride_complex, axes, pocketfft::FORWARD, &data[0][0][0], reinterpret_cast<Complex*>(&fft_data[0][0][0]), 1.0);
}

void inverse_fft3d_pocketfft(
    const NRMat3d<Complex>& fft_data,
    Mat3DDoub& out  // 結果を格納する行列（事前準備が必要）
) {
    // 1. 次元と形状の設定
    Int N3 = fft_data.dim1(); // z軸
    Int N2 = fft_data.dim2(); // y軸
    Int N1_complex = fft_data.dim3(); // x軸 (最後の次元サイズ)
    Int N1 = (N1_complex - 1) * 2;      // 元のサイズを復元

    pocketfft::shape_t shape = { (size_t)N3, (size_t)N2, (size_t)N1 };
    pocketfft::shape_t axes = { 0, 1, 2 };

    // 2. ストライドの計算
    pocketfft::stride_t stride_real = {
        (size_t)(N2 * N1 * sizeof(Doub)),
        (size_t)(N1 * sizeof(Doub)),
        sizeof(Doub)
    };
    pocketfft::stride_t stride_complex = {
        (size_t)(N2 * N1_complex * sizeof(Complex)),
        (size_t)(N1_complex * sizeof(Complex)),
        sizeof(Complex)
    };

    // 3. 逆方向FFT (c2r: Complex to Real)
    pocketfft::c2r(shape, stride_complex, stride_real, axes, pocketfft::BACKWARD, reinterpret_cast<const Complex*>(&fft_data[0][0][0]), &out[0][0][0], 1.0);

    // 4. スケーリング
     double scale = 1.0 / (double(N1) * N2 * N3);
    for (Int i = 0; i < N3; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1; ++k) {
                out[i][j][k] *= scale;
            }
        }
    }
}

void fft_deconvolve3d_Winner_NoiseImage_pocketfft(
    const Mat3DDoub& data,
    const Mat3DDoub& kernel,
    const Mat3DDoub& noiseImage,
    Mat3DDoub& out,
    double epsilon,
    double signalSpectol
) {
    // 1. 次元と形状の設定 (以前と同様)
    Int N3 = data.dim1();
    Int N2 = data.dim2();
    Int N1 = data.dim3();
    Int N1_complex = N1 / 2 + 1;

    pocketfft::shape_t shape = { (size_t)N3, (size_t)N2, (size_t)N1 };
    pocketfft::shape_t axes = { 0, 1, 2 };

    // 2. 周波数領域データを格納するためのコンテナを準備 (ここではローカルで作成)
    NRMat3d<Complex> fft_data(N3, N2, N1_complex);
    NRMat3d<Complex> fft_kernel(N3, N2, N1_complex);
    NRMat3d<Complex> fft_noise(N3, N2, N1_complex);

    // 3. 順方向FFT (関数を呼び出し)
    std::cout << "FFT on going..." << std::endl;
    forward_fft3d_pocketfft(data, fft_data);
    std::cout << "Data FFT complete" << std::endl;
    forward_fft3d_pocketfft(kernel, fft_kernel);
    std::cout << "Kernel FFT complete" << std::endl;
    forward_fft3d_pocketfft(noiseImage, fft_noise);
    std::cout << "Noise image FFT complete" << std::endl;

    // 4. 周波数領域でのWienerデコンボリューション (以前と同様)
    std::cout << "Calculating deconvolution in frequency domain..." << std::endl;
    for (Int i = 0; i < N3; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1_complex; ++k) {
                Complex& F = fft_data[i][j][k];
                Complex& H = fft_kernel[i][j][k];
                Complex& N = fft_noise[i][j][k];

                double H_mag2 = std::norm(H);
                double N_mag2 = std::norm(N);

                double noise_term = N_mag2 / signalSpectol;

                double denominator = H_mag2 + noise_term;

                if (denominator < epsilon) {
                    F = Complex(0.0, 0.0);
                } else {
                    F = (F * std::conj(H)) / denominator;
                }
            }
        }
    }

    // 5. 逆方向FFT (関数を呼び出し)
     std::cout << "Inverse FFT on going..." << std::endl;
     Mat3DDoub temp_out(N3, N2, N1);  // tempory image for c2r inverse FFT
    inverse_fft3d_pocketfft(fft_data, temp_out);
    std::cout << "Inverse FFT complete" << std::endl;

    // 6. スケーリング (以前と同様)
    double scale = 1.0 / (double(N1) * N2 * N3);
    for (Int i = 0; i < N3; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1; ++k) {
                out[i][j][k] = temp_out[i][j][k] * scale;
            }
        }
    }

    std::cout << "Deconvolution finished." << std::endl;
}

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
) {
    // 1. 次元と形状の設定
    Int N3 = data.dim1();
    Int N2 = data.dim2();
    Int N1 = data.dim3();
    Int N1_complex = N1 / 2 + 1;

    if (fft_data.dim1() != N3 || fft_data.dim2() != N2 || fft_data.dim3() != N1_complex)
      throw runtime_error("fft_data size is not correct");
    if (fft_kernel.dim1() != N3 || fft_kernel.dim2() != N2 || fft_kernel.dim3() != N1_complex)
      throw runtime_error("fft_kernel size is not correct");
    if (fft_noise.dim1() != N3 || fft_noise.dim2() != N2 || fft_noise.dim3() != N1_complex)
      throw runtime_error("fft_noise size is not correct");

    // 2. 順方向FFT (関数を呼び出し)
    std::cout << "FFT on going..." << std::endl;
    forward_fft3d_pocketfft(data, fft_data);
    std::cout << "Data FFT complete" << std::endl;
    forward_fft3d_pocketfft(kernel, fft_kernel);
    std::cout << "Kernel FFT complete" << std::endl;
    forward_fft3d_pocketfft(noiseImage, fft_noise);
    std::cout << "Noise image FFT complete" << std::endl;

    // 3. 周波数領域でのWienerデコンボリューション
    std::cout << "Calculating deconvolution in frequency domain..." << std::endl;
    for (Int i = 0; i < N3; ++i) {
        for (Int j = 0; j < N2; ++j) {
            for (Int k = 0; k < N1_complex; ++k) {
                Complex& F = fft_data[i][j][k];
                Complex& H = fft_kernel[i][j][k];
                Complex& N = fft_noise[i][j][k];

                double H_mag2 = std::norm(H);
                double N_mag2 = std::norm(N);

                double noise_term = N_mag2 / signalSpectol;

                double denominator = H_mag2 + noise_term;

                if (denominator < epsilon) {
                    F = Complex(0.0, 0.0);
                } else {
                    F = (F * std::conj(H)) / denominator;
                }
            }
        }
    }

    // 4. 逆方向FFT (関数を呼び出し)
     std::cout << "Inverse FFT on going..." << std::endl;
    inverse_fft3d_pocketfft(fft_data, out);
    std::cout << "Inverse FFT complete" << std::endl;
}