#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cmath>
#include <numeric>
#include <cassert>

#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "FlatField/FlatField.h"

namespace fs = std::filesystem;

// 画像の標準偏差を計算するヘルパー関数
double calculate_stddev(const ImageND& image) {
    if (image.size() == 0) return 0.0;
    double mean = image.getAverage();
    double sq_sum = 0.0;
    for (size_t i = 0; i < image.size(); ++i) {
        sq_sum += (image.data[i] - mean) * (image.data[i] - mean);
    }
    return std::sqrt(sq_sum / image.size());
}

int main(int argc, char* argv[]) {
    // コマンドライン引数のチェック (入力画像パス, 出力画像パス, 出力ビット深度)
    if(argc < 5){
        std::cerr << "Usage: " << argv[0] << " <path_to_input_image.raw> <input_bit_depth> <path_to_output_image.raw> <output_bit_depth>" << std::endl;
        std::cerr << "Example: " << argv[0] << " ../test/image/test.raw 8 corrected_output.raw 32" << std::endl;
        return 1;
    }

    // コマンドライン引数の取得
    const std::string test_image_path = argv[1];
    const int input_bit_depth = std::stoi(argv[2]);
    const std::string output_path = argv[3];
    const int output_bit_depth = std::stoi(argv[4]);

    // --- 1. 実際のデータに合わせたパラメータ設定 ---
    const int width = 1280;
    const int height = 1024;
    const int npoints = 5;              // point1 から point5 まで
    const int nfiles_per_point = 210;   // 各ポイントのファイル数
    const int bit_depth = 8;            // 8bit画像
    const bool is_little_endian = true; // 8bitなので影響なし

    // データのベースディレクトリと、計算結果の保存先
    const std::string data_dir = "../../FFC_points";
    const std::string gain_file = "gain.raw";
    const std::string offset_file = "offset.raw";

    std::cout << "--- Starting Linear FFC Test with REAL data ---" << std::endl;
    std::cout << "Data source: " << data_dir << std::endl;
    std::cout << "Image size: " << width << "x" << height << ", " << bit_depth << "-bit" << std::endl;
    std::cout << "FFC points: " << npoints << ", Files per point: " << nfiles_per_point << std::endl;

    // --- 2. FFCパラメータ（ゲイン・オフセット）を計算 ---
    std::cout << "\n--- Step 1: Calculating FFC parameters (gain and offset) ---" << std::endl;
    if (calc_linear_ffc_params(data_dir, width, height, npoints, nfiles_per_point, bit_depth, is_little_endian)) {
        std::cout << "Successfully calculated and saved '" << gain_file << "' and '" << offset_file << "'." << std::endl;
    } else {
        std::cerr << "Failed to calculate FFC parameters. Aborting." << std::endl;
        std::cerr << "Please check:" << std::endl;
        std::cerr << " - The directory '" << data_dir << "' exists and contains 'point1', 'point2', etc." << std::endl;
        std::cerr << " - Each 'point' directory contains " << nfiles_per_point << " '.raw' files." << std::endl;
        std::cerr << " - The fix in FlatField.cpp ('point_' -> 'point') has been applied." << std::endl;
        return 1;
    }


    // --- 3. 補正対象の画像を選択して読み込み ---
    std::cout << "\n--- Step 2: Applying FFC to a test image ---" << std::endl;

    ImageND image_to_correct(width, height, 1);
    std::cout << "Loading test image: " << test_image_path << std::endl;
    
    if (!loadImageAuto(test_image_path, image_to_correct, input_bit_depth, is_little_endian)) {
        std::cerr << "Failed to load the test image. Aborting." << std::endl;
        return 1;
    }
    // 補正前の状態をfloat形式で保存（補正後と比較しやすいため）
    saveImageAuto("before.raw", image_to_correct, 32, true);


    // --- 4. FFCを適用し、結果を検証 ---
    double avg_before = image_to_correct.getAverage();
    double stddev_before = calculate_stddev(image_to_correct);
    std::cout << "Image BEFORE FFC -> Average: " << avg_before << ", StdDev (non-uniformity): " << stddev_before << std::endl;

    std::string gain_file_path = data_dir + "/" + gain_file;
    std::string offset_file_path = data_dir + "/" + offset_file;

    if (apply_linear_ffc(image_to_correct, gain_file_path, offset_file_path)) {
        std::cout << "Successfully applied linear FFC." << std::endl;
    } else {
        std::cerr << "Failed to apply linear FFC. Aborting." << std::endl;
        return 1;
    }

    // 補正後の画像を保存
    saveImageAuto(output_path, image_to_correct, output_bit_depth, true);

    double avg_after = image_to_correct.getAverage();
    double stddev_after = calculate_stddev(image_to_correct);
    std::cout << "Image AFTER FFC  -> Average: " << avg_after << ", StdDev (non-uniformity): " << stddev_after << std::endl;
    std::cout << "Saved corrected image to '" << output_path << "'." << std::endl;


    // --- 5. 最終結果のサマリー ---
    std::cout << "\n--- Test Summary ---" << std::endl;
    std::cout << "Standard deviation before correction: " << stddev_before << std::endl;
    std::cout << "Standard deviation after correction:  " << stddev_after << std::endl;

    if (stddev_after < stddev_before) {
        double reduction = (1.0 - stddev_after / stddev_before) * 100.0;
        std::cout << "\n[SUCCESS] Standard deviation was reduced by " << reduction << "%. FFC is working." << std::endl;
    } else {
        std::cout << "\n[FAILURE] Standard deviation did not decrease. FFC may not be working correctly." << std::endl;
        return 1;
    }
    
    return 0;
}