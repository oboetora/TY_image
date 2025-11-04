#ifndef RICHARDSON_LUCY_3D_H
#define RICHARDSON_LUCY_3D_H

#include <iostream>
#include <vector>
#include <complex>
#include <stdexcept>
#include <algorithm>
#include <thread>
#include <cmath>

// PocketFFTのヘッダーをインクルード
#include "pocketfft_hdronly.h"

// 3次元データを1次元配列で扱うためのエイリアス
using Vec3D = std::vector<double>;
using Cpx3D = std::vector<std::complex<double>>;

/**
 * @class RichardsonLucy3D
 * @brief 3次元画像用のRichardson-Lucyデコンボリューションを実行するクラス
 */
class RichardsonLucy3D {
public:
    /**
     * @brief コンストラクタ
     * @param depth 画像の奥行き
     * @param height 画像の高さ
     * @param width 画像の幅
     * @param num_threads 使用するスレッド数 (0を指定すると自動検出)
     */
    RichardsonLucy3D(size_t depth, size_t height, size_t width, unsigned int num_threads = 0)
        : D(depth), H(height), W(width), total_size(D * H * W),
          threads(num_threads > 0 ? num_threads : std::thread::hardware_concurrency()) {
        
        if (D == 0 || H == 0 || W == 0) {
            throw std::invalid_argument("Image dimensions must be non-zero.");
        }

        // FFTの形状を設定
        shape_in = {D, H, W};
        shape_out = {D, H, W / 2 + 1};
        axes = {0, 1, 2}; // 3次元すべてでFFT

        // FFT計算用の中間バッファを確保
        size_t complex_size = D * H * (W / 2 + 1);
        fft_buffer_g.resize(complex_size);
        fft_buffer_h.resize(complex_size);
        fft_buffer_f.resize(complex_size);
        conv_result_real.resize(total_size);
    }

    /**
     * @brief Richardson-Lucyデコンボリューションを実行する
     * @param observed_image 観測されたぼやけた画像 (g)
     * @param psf 点像分布関数 (h)
     * @param iterations 反復回数
     * @return 復元された画像 (f)
     */
    Vec3D deconvolve(const Vec3D& observed_image, const Vec3D& psf, int iterations) {
        if (observed_image.size() != total_size || psf.size() != total_size) {
            throw std::invalid_argument("Input image or PSF size does not match initialized dimensions.");
        }

        Vec3D estimate = observed_image;
        Vec3D shifted_psf = fftshift(psf);
        fft_r2c(shifted_psf, fft_buffer_h);
        Cpx3D fft_psf_conj = get_conjugate(fft_buffer_h);

        for (int i = 0; i < iterations; ++i) {
            std::cout << "Iteration " << i + 1 << "/" << iterations << "..." << std::endl;
            
            // a. f_k * h
            fft_r2c(estimate, fft_buffer_f);
            element_wise_multiply(fft_buffer_f, fft_buffer_h, fft_buffer_g);
            fft_c2r(fft_buffer_g, conv_result_real);

            // b. g / (f_k * h)
            Vec3D ratio(total_size);
            for (size_t j = 0; j < total_size; ++j) {
                ratio[j] = observed_image[j] / (conv_result_real[j] + 1e-12);
            }

            // c. ratio * h*
            fft_r2c(ratio, fft_buffer_f);
            element_wise_multiply(fft_buffer_f, fft_psf_conj, fft_buffer_g);
            fft_c2r(fft_buffer_g, conv_result_real);

            // d. f_{k+1} = f_k * [ ... ]
            for (size_t j = 0; j < total_size; ++j) {
                estimate[j] *= conv_result_real[j];
            }
        }

        return estimate;
    }

private:
    size_t D, H, W;
    size_t total_size;
    unsigned int threads;

    pocketfft::shape_t shape_in, shape_out;
    pocketfft::shape_t axes;

    Cpx3D fft_buffer_g, fft_buffer_h, fft_buffer_f;
    Vec3D conv_result_real;

    // 3D FFT (実数 -> 複素数)
    void fft_r2c(const Vec3D& in, Cpx3D& out) {
        // --- 修正点: strideを自前で計算し、正しいAPI `pocketfft::r2c` を呼び出す ---
        pocketfft::stride_t stride_in_bytes(3);
        stride_in_bytes[0] = H * W * sizeof(double);
        stride_in_bytes[1] = W * sizeof(double);
        stride_in_bytes[2] = sizeof(double);

        pocketfft::stride_t stride_out_bytes(3);
        stride_out_bytes[0] = H * shape_out[2] * sizeof(std::complex<double>);
        stride_out_bytes[1] = shape_out[2] * sizeof(std::complex<double>);
        stride_out_bytes[2] = sizeof(std::complex<double>);

        pocketfft::r2c(shape_in, stride_in_bytes, stride_out_bytes, axes, pocketfft::FORWARD,
                         in.data(), out.data(), 1.0, threads);
    }

    // 3D 逆FFT (複素数 -> 実数)
    void fft_c2r(const Cpx3D& in, Vec3D& out) {
        // --- 修正点: strideを自前で計算し、正しいAPI `pocketfft::c2r` を呼び出す ---
        pocketfft::stride_t stride_in_bytes(3); // Complex input
        stride_in_bytes[0] = H * shape_out[2] * sizeof(std::complex<double>);
        stride_in_bytes[1] = shape_out[2] * sizeof(std::complex<double>);
        stride_in_bytes[2] = sizeof(std::complex<double>);

        pocketfft::stride_t stride_out_bytes(3); // Real output
        stride_out_bytes[0] = H * W * sizeof(double);
        stride_out_bytes[1] = W * sizeof(double);
        stride_out_bytes[2] = sizeof(double);

        pocketfft::c2r(shape_in, stride_in_bytes, stride_out_bytes, axes, pocketfft::BACKWARD,
                       in.data(), out.data(), 1.0, threads);
        
        // 逆FFT後のスケール補正
        double scale = 1.0 / total_size;
        for (double& val : out) {
            val *= scale;
        }
    }

    void element_wise_multiply(const Cpx3D& a, const Cpx3D& b, Cpx3D& result) {
        for (size_t i = 0; i < a.size(); ++i) {
            result[i] = a[i] * b[i];
        }
    }
    
    Cpx3D get_conjugate(const Cpx3D& in) {
        Cpx3D out(in.size());
        for (size_t i = 0; i < in.size(); ++i) {
            out[i] = std::conj(in[i]);
        }
        return out;
    }

    Vec3D fftshift(const Vec3D& in) {
        Vec3D out(total_size);
        size_t cD = D / 2;
        size_t cH = H / 2;
        size_t cW = W / 2;

        for (size_t z = 0; z < D; ++z) {
            for (size_t y = 0; y < H; ++y) {
                for (size_t x = 0; x < W; ++x) {
                    size_t nz = (z + cD) % D;
                    size_t ny = (y + cH) % H;
                    size_t nx = (x + cW) % W;
                    out[nz * H * W + ny * W + nx] = in[z * H * W + y * W + x];
                }
            }
        }
        return out;
    }
};

#endif // RICHARDSON_LUCY_3D_H