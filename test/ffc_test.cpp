#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <cmath>
#include <numeric>
#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "FlatField/FlatField.h"

namespace fs = std::filesystem;

// FFC適用処理
bool process_image(const std::string& input_path, const std::string& output_path, 
                   int input_bit_depth, int output_bit_depth, 
                   const std::string& gain_path, const std::string& offset_path, 
                   int width, int height, bool is_little_endian) 
{
    std::cout << "  Loading: " << input_path << std::endl;

    // ImageNDオブジェクトの初期化
    ImageND image_to_correct(width, height, 1);
    
    // 画像のロード
    if (!loadImageAuto(input_path, image_to_correct, input_bit_depth, is_little_endian)) {
        std::cerr << "  Failed to load image: " << input_path << std::endl;
        return false;
    }

    // FFC適用
    if (apply_linear_ffc(image_to_correct, gain_path, offset_path)) {
        
        // 補正後の画像を保存
        saveImageAuto(output_path, image_to_correct, output_bit_depth, true);
        
        std::cout << "  -> Corrected and saved to: " << output_path << std::endl;
        
        return true;
    } else {
        std::cerr << "  Failed to apply linear FFC to " << input_path << "." << std::endl;
        return false;
    }
}


int main(int argc, char* argv[]) {
    // --- コマンドライン引数のチェックと取得 ---
    if(argc < 5){
        std::cerr << "Usage: " << argv[0] << " <input_path (file/dir)> <input_bit_depth> <output_path (file/dir)> <output_bit_depth>" << std::endl;
        std::cerr << "Example (Single File): " << argv[0] << " input.raw 16 corrected.raw 32" << std::endl;
        std::cerr << "Example (Batch Dir): " << argv[0] << " input_dir/ 16 output_dir/ 32" << std::endl;
        return 1;
    }

    const std::string input_path = argv[1];
    const int input_bit_depth = std::stoi(argv[2]);
    const std::string output_path = argv[3];
    const int output_bit_depth = std::stoi(argv[4]);

    // --- FFC共通パラメータ設定 ---
    const int width = 1280;
    const int height = 1024;
    const int npoints = 5;              
    const int nfiles_per_point = 210;   
    const int bit_depth = 8;            // FFCパラメータ計算時のビット深度
    const bool is_little_endian = true; 

    // FFCパラメータファイルのパス定義
    const std::string data_dir = "../../FFC_points"; // FFCデータセットのベースディレクトリ
    const std::string gain_file = "gain.raw";
    const std::string offset_file = "offset.raw";
    std::string gain_file_path = data_dir + "/" + gain_file;
    std::string offset_file_path = data_dir + "/" + offset_file;


    std::cout << "--- Starting Linear FFC Processing ---" << std::endl;
    std::cout << "Image size: " << width << "x" << height << ", Input Bit: " << input_bit_depth << std::endl;


    // --- FFCパラメータ（ゲイン・オフセット）を計算（または確認） ---
    std::cout << "\n--- Step 1: Calculating FFC parameters ---" << std::endl;
    
    if (calc_linear_ffc_params(data_dir, width, height, npoints, nfiles_per_point, bit_depth, is_little_endian)) {
        std::cout << "Successfully calculated and saved parameters: " << gain_file_path << ", " << offset_file_path << std::endl;
    } else {
        std::cerr << "Failed to calculate FFC parameters. Aborting." << std::endl;
        return 1;
    }


    std::cout << "\n--- Step 2: Applying FFC ---" << std::endl;
    
    // --- 入力パスのタイプを判別し、処理を分岐 ---
    fs::file_status input_status;
    try {
        input_status = fs::status(input_path);
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Error checking input path: " << e.what() << std::endl;
        return 1;
    }


    if (fs::is_regular_file(input_status)) {
        // ========== A. 単一ファイル処理 ==========
        std::cout << "Detected single file input: " << input_path << std::endl;
        
        if (!process_image(input_path, output_path, input_bit_depth, output_bit_depth, 
                          gain_file_path, offset_file_path, width, height, is_little_endian)) 
        {
            std::cerr << "Error processing single file." << std::endl;
            return 1;
        }

    } else if (fs::is_directory(input_status)) {
        // ========== B. ディレクトリ（バッチ）処理 ==========
        std::cout << "Detected directory input: " << input_path << ". Starting batch process." << std::endl;
        
        const std::string input_dir = input_path;
        const std::string output_dir = output_path;

        // 出力ディレクトリの作成
        if (!fs::exists(output_dir)) {
            fs::create_directories(output_dir);
            std::cout << "Created output directory: " << output_dir << std::endl;
        }
        
        int processed_count = 0;
        int skipped_count = 0;

        for (const auto& entry : fs::directory_iterator(input_dir)) {
            if (entry.is_regular_file() && entry.path().extension() == ".raw") {
                
                const std::string input_file_path = entry.path().string();
                const std::string file_name = entry.path().filename().string();
                
                // 出力パスを定義 (出力ディレクトリ + ファイル名)
                std::string output_file_path = output_dir + "/" + file_name; 

                // FFC適用
                if (process_image(input_file_path, output_file_path, input_bit_depth, output_bit_depth, 
                                  gain_file_path, offset_file_path, width, height, is_little_endian)) 
                {
                    processed_count++;
                } else {
                    skipped_count++;
                }
            }
        }
        
        std::cout << "\n--- Batch Summary ---" << std::endl;
        std::cout << "Processed: " << processed_count << " files, Skipped: " << skipped_count << " files." << std::endl;

    } else {
        std::cerr << "Error: Input path is neither a regular file nor a directory. (" << input_path << ")" << std::endl;
        return 1;
    }
    
    std::cout << "--- Processing finished successfully. ---" << std::endl;
    return 0;
}