#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"

#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"
#include "Image/Filter.h"


#include "FlatField/FlatField.h"


#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"

#include "SurfaceDetection/SurfaceDetection.h"
#include "ClusterToPointCloud/ClusterToPointCloud.h"    

#include "PointCloud/PointCloud.h"

#include "Track/Track.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <string>

#include <cstddef>   // for std::size_t
#include <algorithm> // for std::sort, std::nth_element
#include <numeric>   // for std::accumulate
#include <stdexcept> // for std::out_of_range
#include <algorithm>
#include <numeric>
#include <span>
#include <omp.h> // Include OpenMP header

std::string inputDir = "G:\\PSF\\RepeatMeasure\\sample1_Center_100nmpitch";
std::string calibrationDir = "C:\\Scanning\\Calibration\\FFC\\2025_08_07";

int width = 1280;
int height = 1024;
int depth = 300;

int ndata = 100;


void zaxis_shading_correction(ImageND& images);
float estimate_background(ImageND input);
void extract_top5percent(ImageND& input, size_t N);


int main(int argc, char* argv[]) {
    ImageND gain(width,height, 1);
    loadImageAuto(calibrationDir + "\\gain.raw", gain, 32, false);
    ImageND offset(width ,height, 1);
    loadImageAuto(calibrationDir + "\\offset.raw", offset, 32, false);

    int cx = 320, cy = 256, cz = 300;
    int cx0 = (width - cx) / 2;
    int cy0 = (height - cy) / 2;
    int cz0 = (depth - cz) / 2;

    ImageND cropped_gain = crop(gain, cx0, cy0, 0, cx, cy, 1);
    ImageND cropped_offset = crop(offset, cx0, cy0, 0, cx, cy, 1);

    std::string cropped_gain_path = inputDir + "\\cropped_gain.raw";
    std::string cropped_offset_path = inputDir + "\\cropped_offset.raw";
    saveImageAuto(cropped_gain_path, cropped_gain, 32, false);
    saveImageAuto(cropped_offset_path, cropped_offset, 32, false);
    
    std::vector< ImageND> all_images;

    for(int n = 0; n < ndata; n++){
        std::string inputDir_num = inputDir + "\\" + std::to_string(n);
        std::string outputDir = inputDir_num + "\\Basic_Preparation_ZSC";
        std::string outputDir_FFC = outputDir + "\\FFC";
        std::string outputDir_ZSC = outputDir + "\\ZSC";

        // Load image
        ImageND original_img(width, height, depth);
        loadImageAuto(inputDir_num, original_img, 8, false);

        ImageND img = crop(original_img, cx0, cy0, 0, cx, cy, cz);
        


        // Apply flat-field correction
        // apply_linear_ffc(img, calibrationDir + "\\gain.raw", calibrationDir + "\\offset.raw");

        //  Parallelize the inner loop
        #pragma omp parallel for
        for(int i = 0;i < img.depth; ++i){
            ImageND slice = img.crop(0, 0, i, img.width, img.height, 1);
            
            apply_linear_ffc(slice, cropped_gain_path, cropped_offset_path);

            //Need to copy back to the main image. This is also thread safe because each slice is processed by a single thread
            for(int y = 0; y < cy; ++y){
                for(int x = 0; x < cx; ++x){
                    img.at(x, y, i) = slice.at(x, y, 0);
                }
            }
        }

            // Save FFC image
        makeDirectory(outputDir);
        makeDirectory(outputDir_FFC);



        zaxis_shading_correction(img);

        makeDirectory(outputDir_ZSC);
        saveImageAuto(outputDir_ZSC, img, 32, false);
        
    }


    return 0;
}


float estimate_background(ImageND input) {
    float* data = input.data;
    size_t N = input.width * input.height;
    std::span<float> span_data(data, N);

    size_t k = static_cast<size_t>(N * 0.05); // 上位5%
    if (k == 0) k = 1;

    // nth_element で上位kを前に
    std::nth_element(span_data.begin(), span_data.begin() + k, span_data.end(),
                     std::greater<float>());

    // 上位kの平均を背景レベルとする
    float sum = std::accumulate(span_data.begin(), span_data.begin() + k, 0.0f);
    return sum / k;
}

void zaxis_shading_correction(ImageND& images) {
    size_t N = images.width * images.height;
    int nimages = images.depth;
    // まず各スライスごとの背景を計算
    std::vector<float> backgrounds;
    backgrounds.reserve(images.depth);

    for (int i = 0; i < nimages; i++) {
        ImageND slice = crop(images, 0,0,i,images.width, images.height, 1);
        float bg = estimate_background(slice);
        backgrounds.push_back(bg);
    }

    // 全体の基準を決める（例: 平均背景値）
    float global_bg = std::accumulate(backgrounds.begin(), backgrounds.end(), 0.0f) 
                      / backgrounds.size();

    // 補正（スケーリング方式）
    for (size_t i = 0; i < images.depth; i++) {
        float scale = global_bg / backgrounds[i];
        
        for (size_t j = 0; j < N; j++) {
            images.at(j%images.width, j/images.width, i) *= scale;
        }
    }
}