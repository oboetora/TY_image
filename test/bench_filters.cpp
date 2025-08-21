#include <benchmark/benchmark.h>
#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Filter.h"
#include <string>
#include <filesystem>

// グローバル変数 (ベンチマーク対象とする画像) は、ベンチマーク関数内で毎回読み直さなくても良い場合に利用
static ImageND original_image(1280, 1024, 1);

// 前処理: 画像の読み込み
static void SetupImage() {
    // std::string inputPath = "../test/image/test.raw";
    std::string inputPath = "../test_build/test_image_after.raw";
    int bitDepthIn = 32;
    bool littleEndian = true;

    // --- ここからデバッグコード ---
    // std::filesystem::path current_dir = std::filesystem::current_path();
    // std::filesystem::path image_path(inputPath);
    // std::filesystem::path absolute_image_path = std::filesystem::absolute(image_path);

    // std::cerr << "[DEBUG] Current working directory: " << current_dir << std::endl;
    // std::cerr << "[DEBUG] Trying to access file at relative path: " << image_path << std::endl;
    // std::cerr << "[DEBUG] Which resolves to absolute path: " << absolute_image_path << std::endl;
    // std::cerr << "[DEBUG] Does file exist? " << (std::filesystem::exists(absolute_image_path) ? "Yes" : "No") << std::endl;
    // --- ここまでデバッグコード ---

    if (!loadImageAuto(inputPath, original_image, bitDepthIn, littleEndian)) {
        // エラーメッセージをより詳細にする
        throw std::runtime_error("Failed to load test image");
    }
    std::cout << "[INFO] Image loaded successfully." << std::endl;
}

// ガウシアンフィルタのベンチマーク
static void BM_GaussianFilter(benchmark::State& state) {
    // state.range(0) は1500となっているので、1000で割る
    double sigma = state.range(0) / 1000.0;
    int kernel_size_gauss = state.range(1);
    for (auto _ : state) {
        // 実行時間のみ計測
        ImageND output = gaussianFilter(original_image, kernel_size_gauss, sigma);
        benchmark::DoNotOptimize(output);
    }
}

// メディアンフィルタのベンチマーク
static void BM_MedianFilter(benchmark::State& state) {
    int kernel_size_median = state.range(0);
    for (auto _ : state) {
        ImageND output = medianFilter(original_image, kernel_size_median);
        benchmark::DoNotOptimize(output);
    }
}

int main(int argc, char** argv) {
    try {
        SetupImage();
    } catch (const std::exception& e) {
        std::cerr << "Setup failed: " << e.what() << std::endl;
        return 1;
    }
    benchmark::Initialize(&argc, argv);
    benchmark::RunSpecifiedBenchmarks();
    return 0;
}

// ベンチマーク登録: 例えば、sigma=1.5, kernel_size_gauss=3 で評価する
BENCHMARK(BM_GaussianFilter)->Args({1500, 3});
BENCHMARK(BM_GaussianFilter)->Args({1500, 5});
BENCHMARK(BM_GaussianFilter)->Args({1500, 11});


// メディアンフィルタ: kernel_size=3
BENCHMARK(BM_MedianFilter)->Arg(7);
BENCHMARK(BM_MedianFilter)->Arg(11);
BENCHMARK(BM_MedianFilter)->Arg(13);
