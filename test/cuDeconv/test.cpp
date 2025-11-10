#define CATCH_CONFIG_MAIN  // Catch2 の main 関数を定義 (1回だけ)
#include "catch.hpp"
#include "Image/ImageND.h" // ImageND のヘッダをインクルード
#include "FFT/CuFFTWrapper.h" // CuFFTWrapperのヘッダをインクルード

#include <cmath>
#define M_PI 3.14159265



// CuFFTWrapper のテストケース
TEST_CASE("CuFFTWrapper forward and inverse FFT", "[CuFFTWrapper]") {
    int width = 10; // サイズを小さくしてテスト時間を短縮
    int height = 32;
    int depth = 1;

    // 入力画像を生成
    ImageND inputImage(width, height, depth);

    // 画像に簡単なパターンを設定 (例: sin波)
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            inputImage.at(x, y) = sin(2.0 * M_PI * x / width) + cos(2.0 * M_PI * y / height);
        }
    }

    // CuFFTWrapper のインスタンスを作成
    CuFFTWrapper fftWrapper(&inputImage);

    // Forward FFT を実行
    fftWrapper.forwardFFT();

    // Inverse FFT を実行
    fftWrapper.inverseFFT();

    // 結果をGPUからコピーする
    ImageND reconstructedImage(width, height, depth);

    fftWrapper.getGpuImageData(reconstructedImage);

    // 元の画像と復元された画像が近いことを確認 (許容誤差を設定)
    double tolerance = 0.01f; // 誤差許容範囲

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            // std::cout << reconstructedImage.at(x, y) << " : " << inputImage.at(x,y) << std::endl;
            REQUIRE(reconstructedImage.at(x, y) == Approx(inputImage.at(x, y)).epsilon(tolerance));
        }
    }
}

TEST_CASE("CuFFTWrapper forward and inverse FFT - Larger Image", "[CuFFTWrapper]") {
    int width = 64;
    int height = 128;
    int depth = 1;

    ImageND inputImage(width, height, depth);

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            inputImage.at(x, y) = sin(2.0 * M_PI * x / width) + cos(2.0 * M_PI * y / height);
        }
    }

    CuFFTWrapper fftWrapper(&inputImage);
    fftWrapper.forwardFFT();
    fftWrapper.inverseFFT();

    ImageND reconstructedImage(width, height, depth);
    fftWrapper.getGpuImageData(reconstructedImage);

    double tolerance = 0.01f;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            REQUIRE(reconstructedImage.at(x, y) == Approx(inputImage.at(x, y)).epsilon(tolerance));
        }
    }
}

TEST_CASE("CuFFTWrapper forward and inverse FFT - 3D Image", "[CuFFTWrapper]") {
    int width = 32;
    int height = 64;
    int depth = 8;  // 3D データ

    ImageND inputImage(width, height, depth);

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                inputImage.at(x, y, z) = sin(2.0 * M_PI * x / width) + cos(2.0 * M_PI * y / height) + sin(2.0 * M_PI * z / depth);
            }
        }
    }

    CuFFTWrapper fftWrapper(&inputImage);
    fftWrapper.forwardFFT();
    fftWrapper.inverseFFT();

    ImageND reconstructedImage(width, height, depth);
    fftWrapper.getGpuImageData(reconstructedImage);

    double tolerance = 0.01f;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
            // std::cout << reconstructedImage.at(x, y,z) << " : " << inputImage.at(x,y,z) << std::endl;

                REQUIRE(std::fabs(reconstructedImage.at(x, y, z) - inputImage.at(x, y, z)) == Approx(0.0f).epsilon(tolerance));
            }
        }
    }
}