#include "FlatField/FlatField.h"
#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include <iostream>
#include <cmath>
#include <string>
#include <limits>
#include <numeric>

//3次多項式フィットのためのROOTヘッダインクルード
// #include <TGraph.h>
// #include <TF1.h>
// #include <TError.h>


bool calc_linear_ffc_params(const std::string& fi_dir, int width, int height, int npoints, int nfiles_per_point, int bit_depth, bool is_little_endian){

    const int size = width * height;
    std::vector<double> point_average_brightness;// 各明るさの段階の画像全体の平均輝度
    point_average_brightness.reserve(npoints);

    std::vector<ImageND> point_average_images;// 各明るさの段階でノイズ除去後の平均画像
    point_average_images.reserve(npoints);

    //明るさの段階npoints段階ループ
    for(int i=0;i<npoints;++i){
        std::string dirname = fi_dir + "/point" + std::to_string(i+1);
        std::vector<ImageND> point_images;
        point_images.reserve(nfiles_per_point);

        for(int j=1;j<=nfiles_per_point;++j){
            std::string filename = dirname + "/frame_" + std::to_string(j) + ".raw";
            ImageND image(width, height, 1);//2D画像として読み込み
            if(loadImageAuto(filename, image, bit_depth, is_little_endian)){
                point_images.push_back(std::move(image));
            }
            else{
                std::cerr << "Failed to load image: " << filename << std::endl;
                return false;
            }
        }

        if(point_images.empty()){
            std::cerr << "No images loaded for point " << i+1 << std::endl;
            return false;
        }

        // 各ポイントの平均画像を計算
        ImageND average_image = ImageND::getAverageImage(point_images);
        point_average_brightness.push_back(average_image.getAverage());
        point_average_images.push_back(std::move(average_image));
    }

    //最小二乗法でゲイン、オフセットの計算
    ImageND gain_image(width, height, 1);
    ImageND offset_image(width, height, 1);

    for(int i=0;i<size;++i){
        double sum_x = 0.0, sum_y = 0.0, sum_xy = 0.0, sum_xx = 0.0;

        for(int j=0;j<npoints;++j){
            double x = point_average_brightness[j];
            double y = point_average_images[j].data[i];

            sum_x += x;
            sum_y += y;
            sum_xy += x * y;
            sum_xx += x * x;
        }

        double d = static_cast<double>(npoints) * sum_xx - sum_x * sum_x;
        //ゼロ除算を避ける
        if(std::abs(d)< 1e-9){
            gain_image.data[i] = 1.0;
            offset_image.data[i] = 0.0;
            continue;
        }

        double gain = (static_cast<double>(npoints) * sum_xy - sum_x * sum_y) / d;
        double offset = (sum_xx * sum_y - sum_xy * sum_x) / d;

        gain_image.data[i] = gain;
        offset_image.data[i] = offset;
    }

    // ゲインとオフセットの画像を保存　32bit floatで保存
    if(!saveImageAuto(fi_dir + "/gain.raw", gain_image, 32, true)){
        std::cerr << "Failed to save gain image." << std::endl;
        return false;
    }

    if(!saveImageAuto(fi_dir + "/offset.raw", offset_image, 32, true)){
        std::cerr << "Failed to save offset image." << std::endl;
        return false;
    }

    return true;
}

bool apply_linear_ffc(ImageND& input_image, const std::string& gain_file, const std::string& offset_file) {
    // ゲインとオフセットの画像を読み込み
    ImageND gain_image(input_image.width, input_image.height,1);
    ImageND offset_image(input_image.width, input_image.height,1);

    if (!loadImageAuto(gain_file, gain_image, 32, true)) {
        std::cerr << "Failed to load gain image: " << gain_file << std::endl;
        return false;
    }

    if (!loadImageAuto(offset_file, offset_image, 32, true)) {
        std::cerr << "Failed to load offset image: " << offset_file << std::endl;
        return false;
    }

    //sizeのチェック
    if(input_image.size() != gain_image.size() || input_image.size() != offset_image.size()) {
        std::cerr << "Input image size does not match gain or offset image size." << std::endl;
        return false;
    }

    const float average_offset = offset_image.getAverage();
    const size_t slice_size = input_image.width * input_image.height;

    //3D画像の場合は各スライスごとに処理
    for(int z = 0; z < input_image.depth; ++z) {

        //スライス開始のインデックス
        const size_t z_offset = z * slice_size;

        //2Dでループ
        for(size_t i=0;i<slice_size;++i){
            //補正対象のピクセルのインデックス
            const size_t pixel_index = z_offset + i;

            //FFCパラメーターのインデックス
            const size_t param_index = i;

            float gain = gain_image.data[param_index];
            if(std::abs(gain) < 1e-6) {
                input_image.data[pixel_index] = 0.0f; // ゼロ除算を避ける
                continue;
            }

            //補正
            float corrected_value = (input_image.data[pixel_index] - offset_image.data[param_index]) / gain;
            corrected_value += average_offset; // 平均オフセットを加える
            input_image.data[pixel_index] = std::clamp(corrected_value, 0.0f, 1.0f);
        }
    }

    return true;
}

// bool calc_cubic_ffc_params(const std::string& fi_dir, int width, int height, int npoints, int nfiles_per_point, int bit_depth, bool is_little_endian) {
//     gErrorIgnoreLevel = kWarning; // ROOTのエラーレベルを設定

//     const int size = width * height;
//     std::vector<double> point_average_brightness; // 各明るさの段階の画像全体の平均輝度
//     point_average_brightness.reserve(npoints);

//     std::vector<ImageND> point_average_images; // 各明るさの段階でノイズ除去後の平均画像
//     point_average_images.reserve(npoints);

//     for(int i = 0; i < npoints; ++i) {
//         std::string dirname = fi_dir + "/point_" + std::to_string(i + 1);
//         std::vector<ImageND> point_images;
//         point_images.reserve(nfiles_per_point);

//         for (int j = 1; j <= nfiles_per_point; ++j) {
//             std::string filename = dirname + "/frame_" + std::to_string(j) + ".raw";
//             ImageND image(width, height, 1); // 2D画像として読み込み
//             if (loadImageAuto(filename, image, bit_depth, is_little_endian)) {
//                 point_images.push_back(std::move(image));
//             } else {
//                 std::cerr << "Failed to load image: " << filename << std::endl;
//                 return false;
//             }
//         }

//         if (point_images.empty()) {
//             std::cerr << "No images loaded for point " << i + 1 << std::endl;
//             return false;
//         }

//         // 各ポイントの平均画像を計算
//         ImageND average_image = ImageND::getAverageImage(point_images);
//         point_average_brightness.push_back(average_image.getAverage());
//         point_average_images.push_back(std::move(average_image));
//     }

//     //ROOTのグラフを使用して3次多項式フィット
//     ImageND a_image(width, height, 1);
//     ImageND b_image(width, height, 1);
//     ImageND c_image(width, height, 1);
//     ImageND d_image(width, height, 1);

//     TF1 fitter("fitter", "pol3", 0, 1.0); // 3次多項式フィッター

//     for(int i = 0;i < size;++i){
//         std::vector<double> y_values(npoints);
//         for(int j = 0; j < npoints; ++j) {
//             y_values[j] = point_average_images[j].data[i];
//         }
//         TGraph graph(npoints, point_average_brightness.data(), y_values.data());
//         graph.Fit(&fitter, "Q"); // フィット実行

//         //get param
//         double d = fitter.GetParameter(0);
//         double c = fitter.GetParameter(1);
//         double b = fitter.GetParameter(2);
//         double a = fitter.GetParameter(3);

//         a_image.data[i] = a;
//         b_image.data[i] = b;
//         c_image.data[i] = c;
//         d_image.data[i] = d;
//     }

//     // ゲインとオフセットの画像を保存　32bit floatで保存
//     if(!saveImageAuto(fi_dir + "/a.raw", a_image, 32, true)){
//         std::cerr << "Failed to save a_image." << std::endl;
//         return false;
//     }
//     if(!saveImageAuto(fi_dir + "/b.raw", b_image, 32, true)){
//         std::cerr << "Failed to save b_image." << std::endl;
//         return false;
//     }
//     if(!saveImageAuto(fi_dir + "/c.raw", c_image, 32, true)){
//         std::cerr << "Failed to save c_image." << std::endl;
//         return false;
//     }
//     if(!saveImageAuto(fi_dir + "/d.raw", d_image, 32, true)){
//         std::cerr << "Failed to save d_image." << std::endl;
//         return false;
//     }

//     return true;
// }

// ImageND apply_cubic_ffc(const ImageND& input_image,const std::string& param_dir){
//     const int width = input_image.width;
//     const int height = input_image.height;
//     const int depth = input_image.depth;

//     ImageND a_image(width, height, 1);
//     ImageND b_image(width, height, 1);
//     ImageND c_image(width, height, 1);
//     ImageND d_image(width, height, 1);

//     //load parameters
//     if(!loadImageAuto(param_dir + "/a.raw", a_image, 32,true)){
//         std::cerr << "Failed to load a_image." << std::endl;
//     }
//     if(!loadImageAuto(param_dir + "/b.raw", b_image, 32,true)){
//         std::cerr << "Failed to load b_image." << std::endl;
//     }
//     if(!loadImageAuto(param_dir + "/c.raw", c_image, 32,true)){
//         std::cerr << "Failed to load c_image." << std::endl;
//     }
//     if(!loadImageAuto(param_dir + "/d.raw", d_image, 32,true)){
//         std::cerr << "Failed to load d_image." << std::endl;
//     }

//     //補正後の画像格納
//     ImageND corrected_image(width, height, depth);

//     const size_t slice_size = width * height;

//     //3D画像の場合は各スライスごとに処理
//     for(int z=0;z<depth;++z){
//         const size_t z_offset = z * slice_size;

//         for(size_t i=0;i<slice_size;++i){
//             const size_t pixel_index = z_offset + i;
//             const size_t param_index = i;

//             //入力画像のピクセル値
//             float x = input_image.data[pixel_index];

//             float corrected_value = a_image.data[param_index] * x * x * x +
//                                     b_image.data[param_index] * x * x +
//                                     c_image.data[param_index] * x +
//                                     d_image.data[param_index];

//             corrected_image.data[pixel_index] = std::clamp(corrected_value, 0.0f, 1.0f);
//         }
//     }

//     return corrected_image;
// }