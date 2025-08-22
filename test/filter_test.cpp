#include <iostream>
#include <vector>
#include <string>
#include <cstdlib> // for std::atoi

// 必要なヘッダファイルをインクルード
#include "Image/ImageND.h" 
#include "Image/RawIO.h"   
#include "Image/Filter.h"  

// ./filter_test ../test/image/test.raw ../test/image/ 1280 1024 1 8 8 1


int main(int argc, char* argv[]) {
    // コマンドライン引数の数を調整
    if (argc != 9) {
        std::cerr << "This program tests Gaussian and Median filters.\n\n"
                  << "Usage:\n"
                  << argv[0] << " <input_path> <output_base_path> <width> <height> <depth> <bitDepthIn> <bitDepthOut> <littleEndian>\n\n"
                  << "Example:\n"
                  << argv[0] << " input.raw output_dir/filtered_image 128 128 64 16 32 1\n\n"
                  << "This will generate:\n"
                  << " - output_dir/filtered_image_gaussian.raw\n"
                  << " - output_dir/filtered_image_median.raw\n";
        return 1;
    }

    // 1. コマンドライン引数の解析
    std::string inputPath = argv[1];
    std::string outputBasePath = argv[2]; // 出力ファイル名のベース部分
    int width = std::atoi(argv[3]);
    int height = std::atoi(argv[4]);
    int depth = std::atoi(argv[5]);
    int bitDepthIn = std::atoi(argv[6]);
    int bitDepthOut = std::atoi(argv[7]);
    bool littleEndian = (std::atoi(argv[8]) != 0);

    std::cout << "--- Filter Test Program ---\n";
    std::cout << "Input: " << inputPath << "\n";
    std::cout << "Dimensions: " << width << "x" << height << "x" << depth << "\n";
    std::cout << "---------------------------\n\n";

    try {
        // 2. 元画像の読み込み
        ImageND original_image(width, height, depth);
        std::cout << "Loading original image...\n";
        if (!loadImageAuto(inputPath, original_image, bitDepthIn, littleEndian)) {
            std::cerr << "Error: Failed to load image from " << inputPath << ".\n";
            return 1;
        }
        std::cout << "Image loaded successfully.\n";
        std::cout << "Value of the first pixel: " << original_image.at(0, 0, 0) << "\n\n";

        // 3. ガウシアンフィルタの適用と保存
        std::cout << "--- Applying Gaussian Filter ---\n";
        double sigma = 1.5;
        int kernel_size_gauss = 3;
        std::cout << "Parameters: sigma=" << sigma << ", kernel_size=" << kernel_size_gauss << "\n";

        ImageND gaussian_filtered_image = gaussianFilter(original_image, kernel_size_gauss, sigma);

        std::string gaussianOutputPath = outputBasePath + "fast_gaussian.raw";
        std::cout << "Saving Gaussian filtered image to " << gaussianOutputPath << "...\n";
        if (!saveImageAuto(gaussianOutputPath, gaussian_filtered_image, bitDepthOut, littleEndian)) {
            std::cerr << "Error: Failed to save Gaussian filtered image.\n";
            // エラーが発生しても処理を続行する場合もあるが、ここでは終了する
            return 1;
        }
        std::cout << "Gaussian filtered image saved successfully.\n\n";
        
        // 4. メディアンフィルタの適用と保存
        std::cout << "--- Applying Median Filter ---\n";
        int kernel_size_median = 11;
        std::cout << "Parameters: kernel_size=" << kernel_size_median << "\n";

        ImageND median_filtered_image = medianFilter(original_image, kernel_size_median);

        std::string medianOutputPath = outputBasePath + "fast_median.raw";
        std::cout << "Saving Median filtered image to " << medianOutputPath << "...\n";
        if (!saveImageAuto(medianOutputPath, median_filtered_image, bitDepthOut, littleEndian)) {
            std::cerr << "Error: Failed to save Median filtered image.\n";
            return 1;
        }
        std::cout << "Median filtered image saved successfully.\n\n";

        // 5. GPU版メディアンフィルタの適用と保存
        std::cout << "--- Applying Median Filter (GPU) ---\n";
        std::cout << "Parameters: kernel_size=" << kernel_size_median << "\n";

        // GPU版の関数を呼び出す
        ImageND median_gpu_filtered_image = medianFilterGPU(original_image, kernel_size_median);

        std::string medianGPUOutputPath = outputBasePath + "fast_median_gpu.raw";
        std::cout << "Saving GPU Median filtered image to " << medianGPUOutputPath << "...\n";
        if (!saveImageAuto(medianGPUOutputPath, median_gpu_filtered_image, bitDepthOut, littleEndian)) {
            std::cerr << "Error: Failed to save GPU Median filtered image.\n";
            return 1;
        }
        std::cout << "GPU Median filtered image saved successfully.\n\n";

        std::cout << "--- Test Finished ---\n";

    } catch (const std::exception& e) {
        // ImageNDのコンストラクタやat()、フィルタ関数内での例外をキャッチ
        std::cerr << "An unexpected error occurred: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}