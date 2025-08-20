#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "NR3/NRMatrix.h"

// 2Dガウス畳み込み・逆畳み込みテスト
TEST_CASE("NRMatrix 2D FFT convolution and deconvolution restore original data") {
    int W = 8, H = 8;
    ImageND data(W, H, 1), kernel(W, H, 1);

    // 元データ: 2Dガウス
    double sigma_data = 2.0;
    int cx = W / 2, cy = H / 2;
    double sum_data = 0.0;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            double dx = x - cx, dy = y - cy;
            float v = std::exp(-0.5 * (dx * dx + dy * dy) / (sigma_data * sigma_data));
            data.at(x, y, 0) = v;
            sum_data += v;
        }
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            data.at(x, y, 0) /= sum_data;

    // カーネル: 2Dガウス
    double sigma_kernel = 1.0;
    double sum_kernel = 0.0;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            double dx = x - cx, dy = y - cy;
            float v = std::exp(-0.5 * (dx * dx + dy * dy) / (sigma_kernel * sigma_kernel));
            kernel.at(x, y, 0) = v;
            sum_kernel += v;
        }
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            kernel.at(x, y, 0) /= sum_kernel;

    ImageND conv = NRMatrix::convolve2D(data, kernel);
    ImageND recon = NRMatrix::deconvolve2D(conv, kernel);

    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            REQUIRE(recon.at(x, y, 0) == Approx(data.at(x, y, 0)).epsilon(1e-3));
}

// 3Dガウス畳み込み・逆畳み込みテスト
TEST_CASE("NRMatrix 3D FFT convolution and deconvolution restore original data") {
    int W = 4, H = 4, D = 4;
    ImageND data(W, H, D), kernel(W, H, D);

    // 元データ: 3Dガウス
    double sigma_data = 2.0;
    int cx = W / 2, cy = H / 2, cz = D / 2;
    double sum_data = 0.0;
    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double dx = x - cx, dy = y - cy, dz = z - cz;
                float v = std::exp(-0.5 * (dx * dx + dy * dy + dz * dz) / (sigma_data * sigma_data));
                data.at(x, y, z) = v;
                sum_data += v;
            }
    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                data.at(x, y, z) /= sum_data;

    // カーネル: 3Dガウス
    double sigma_kernel = 1.0;
    double sum_kernel = 0.0;
    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double dx = x - cx, dy = y - cy, dz = z - cz;
                float v = std::exp(-0.5 * (dx * dx + dy * dy + dz * dz) / (sigma_kernel * sigma_kernel));
                kernel.at(x, y, z) = v;
                sum_kernel += v;
            }
    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                kernel.at(x, y, z) /= sum_kernel;

    ImageND conv = NRMatrix::convolve3D(data, kernel);
    ImageND recon = NRMatrix::deconvolve3D(conv, kernel);

    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                REQUIRE(recon.at(x, y, z) == Approx(data.at(x, y, z)).epsilon(1e-3));
}

// 2D FFT/IFFTテスト
TEST_CASE("NRMatrix 2D FFT and IFFT restore original data") {
    int W = 8, H = 8;
    ImageND data(W, H, 1);

    // 元データ: 2Dガウス
    double sigma_data = 2.0;
    int cx = W / 2, cy = H / 2;
    double sum_data = 0.0;
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) {
            double dx = x - cx, dy = y - cy;
            float v = std::exp(-0.5 * (dx * dx + dy * dy) / (sigma_data * sigma_data));
            data.at(x, y, 0) = v;
            sum_data += v;
        }
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            data.at(x, y, 0) /= sum_data;

    ImageND spectrum = NRMatrix::fft2D(data);
    ImageND recon = NRMatrix::ifft2D(spectrum);

    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            REQUIRE(recon.at(x, y, 0)/(H*W/2) == Approx(data.at(x, y, 0)).epsilon(1e-3));
}

// 3D FFT/IFFTテスト
TEST_CASE("NRMatrix 3D FFT and IFFT restore original data") {
    int W = 4, H = 4, D = 4;
    ImageND data(W, H, D);

    // 元データ: 3Dガウス
    double sigma_data = 2.0;
    int cx = W / 2, cy = H / 2, cz = D / 2;
    double sum_data = 0.0;
    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                double dx = x - cx, dy = y - cy, dz = z - cz;
                float v = std::exp(-0.5 * (dx * dx + dy * dy + dz * dz) / (sigma_data * sigma_data));
                data.at(x, y, z) = v;
                sum_data += v;
            }
    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                data.at(x, y, z) /= sum_data;

    ImageND spectrum = NRMatrix::fft3D(data);
    ImageND recon = NRMatrix::ifft3D(spectrum);

    for (int z = 0; z < D; ++z)
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                REQUIRE(recon.at(x, y, z)/(D*H*W/2) == Approx(data.at(x, y, z)).epsilon(1e-3));
}