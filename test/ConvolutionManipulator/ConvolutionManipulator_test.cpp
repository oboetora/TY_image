#include <gtest/gtest.h>
#include "NR3/ConvolutionManipulator.h"
#include <cmath>
#include <random>
#define _USE_MATH_DEFINES
#include <math.h>

class ConvolutionManipulatorTest : public ::testing::Test {
protected:
    // サイズは2の累乗に近い数値を使用（FFTの効率のため）
    static constexpr int width = 32;
    static constexpr int height = 32;
    static constexpr int depth = 16;
    NR3::ConvolutionManipulator conv;
    
    // テスト用の3D画像を作成（サイン波 + ガウシアンノイズ）
    static ImageND createTestImage() {
        ImageND img(width, height, depth);
        
        std::mt19937 gen(42); // 固定シード
        std::normal_distribution<float> noise(0.0f, 0.1f);
        
        for(int z = 0; z < depth; ++z) {
            for(int y = 0; y < height; ++y) {
                for(int x = 0; x < width; ++x) {
                    // 基本のサイン波
                    float val = std::sin(2.0f * M_PI * x / width) * 
                              std::sin(2.0f * M_PI * y / height) *
                              std::sin(2.0f * M_PI * z / depth);
                    // ノイズ追加
                    val += noise(gen);
                    img.at(x, y, z) = val;
                }
            }
        }
        return img;
    }
};

// FFTのラウンドトリップテスト（r2c -> c2r）
TEST_F(ConvolutionManipulatorTest, RoundTripTest) {
    auto img = createTestImage();
    
    // FFT実行
    NR3::Complex3DArray<double> fft_result;
    conv.fft_r2c(img, fft_result);
    
    // 逆FFT実行
    ImageND reconstructed(width, height, depth);
    conv.ifft_c2r(fft_result, reconstructed);
    
    // 元の画像と再構成画像を比較
    ASSERT_EQ(img.width, reconstructed.width);
    ASSERT_EQ(img.height, reconstructed.height);
    ASSERT_EQ(img.depth, reconstructed.depth);
    
    // 各要素を比較（浮動小数点の誤差を考慮）
    const double epsilon = 1e-5;
    for(int z = 0; z < depth; ++z) {
        for(int y = 0; y < height; ++y) {
            for(int x = 0; x < width; ++x) {
                ASSERT_NEAR(img.at(x,y,z), reconstructed.at(x,y,z), epsilon)
                    << "Mismatch at position (" << x << "," << y << "," << z << ")";
            }
        }
    }
}

// 単一周波数の正弦波を生成
static ImageND createSineWave(int width, int height, int depth, int freq_x) {
    ImageND sine_wave(width, height, depth);
    for(int z = 0; z < depth; ++z) {
        for(int y = 0; y < height; ++y) {
            for(int x = 0; x < width; ++x) {
                sine_wave.at(x,y,z) = std::sin(2.0f * M_PI * freq_x * x / width);
            }
        }
    }
    return sine_wave;
}

// 単一周波数入力のテスト
TEST_F(ConvolutionManipulatorTest, SingleFrequencyTest) {
    const int freq_x = 2; // x方向の周波数
    auto sine_wave = createSineWave(width, height, depth, freq_x);
    
    // FFT実行
    NR3::Complex3DArray<double> fft_result;
    conv.fft_r2c(sine_wave, fft_result);
    
    // freq_x位置にピークがあることを確認
    double max_magnitude = 0.0;
    size_t max_x = 0;
    
    for(size_t x = 0; x < fft_result.nx(); ++x) {
        auto val = std::abs(fft_result(x,0,0));
        if(val > max_magnitude) {
            max_magnitude = val;
            max_x = x;
        }
    }
    
    // freq_x位置（または width-freq_x位置）にピークがあることを確認
    ASSERT_TRUE(max_x == freq_x || max_x == width-freq_x)
        << "Peak frequency not at expected position. Found at: " << max_x;
}