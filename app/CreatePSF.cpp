#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"
#include "function.h"

#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"

#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"

#include "SurfaceDetection/SurfaceDetection.h"
#include "ClusterToPointCloud/ClusterToPointCloud.h"    

#include "PointCloud/PointCloud.h"

#include "Track/Track.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"

#include "NR3/NRMatrix.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>
#include <numeric>
#include <span>

#include "TH1F.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TTree.h"


std::string inputDir = "G:\\PSF\\RepeatMeasure\\sample1_Center_100nmpitch";
int width = 320;
int height = 256;
int depth = 300;

int ndata = 100;

void zaxis_shading_correction(ImageND& images);
float estimate_background(ImageND input);
void extract_top5percent(ImageND& input, size_t N);
float getMedian(ImageND& input, voxel center);

int main(int argc, char* argv[]) {
/********************************************************************
    std::vector< ImageND> all_images;
    for(int n = 0; n < ndata; n++){
        std::string inputDir_num = inputDir + "\\" + std::to_string(n) + "\\Basic_Preparation_ZSC\\FFC";
        std::string outputDir = inputDir + "\\" + std::to_string(n) + "\\Basic_Preparation_ZSC\\ZSC";

        makeDirectory(outputDir);
        // Load image
        ImageND img(width, height, depth);
        loadImageAuto(inputDir_num, img, 32, false);
        zaxis_shading_correction(img);
        saveImageAuto(outputDir, img, 32, false);
        all_images.push_back(img);
    }

    ImageND averageImage = ImageND::getAverageImage(all_images);

    std::string generaloutputDir = inputDir + "\\Average";
    makeDirectory(generaloutputDir);

    saveImageAuto(generaloutputDir, averageImage,32,false);
********************************************************************/
    ImageND averageImage(width, height, depth);
    std::string AverageDir = inputDir + "\\average";
    loadImageAuto(AverageDir, averageImage, 32, false);

//バックグラウンド補正


//切り抜き　132, 94, 15x15
    int psfedgex = 132;
    int psfedgey = 94;
    int psfedgez = 50;
    int psfxrange = 15;
    int psfyrange = 15;
    int psfzrange = 200;
    voxel origin = {psfedgex, psfedgey, psfedgez, 0.0};
    voxel righttop = {psfedgex+psfxrange, psfedgey, psfedgez, 0.0};
    voxel rightbottom = {psfedgex+psfxrange, psfedgey+psfyrange, psfedgez, 0.0};
    voxel leftbottom = {psfedgex, psfedgey + psfyrange, psfedgez, 0.0};


    ImageND psfImage = crop(averageImage, psfedgex, psfedgey, psfedgez, psfxrange, psfyrange, psfzrange);

//


    std::string psfDir = AverageDir + "\\extractedPSF\\0";
    makeDirectory(psfDir);
    saveImageAuto(psfDir, psfImage, 32, false);

    return 0;
}

float getMedian(ImageND& input, voxel center){
    const int radius = 4; // 9x9なので半径は4
    std::vector<float> neighborhood;
    neighborhood.reserve((2 * radius + 1) * (2 * radius + 1));
    int width = input.width;
    int height = input.height;
    int x = center.x;
    int y = center.y;
    
    for (int dy = -radius; dy <= radius; ++dy) {
        int yy = y + dy;
        if (yy < 0 || yy >= height) continue; // はみ出し処理
        for (int dx = -radius; dx <= radius; ++dx) {
            int xx = x + dx;
            if (xx < 0 || xx >= width) continue;
            neighborhood.push_back(input.data[yy * width + xx]);
        }
    }

    if (neighborhood.empty()) {
        return 0.0f; // エリアが空なら0を返す（必要に応じて処理変更）
    }

    size_t n = neighborhood.size();
    size_t mid = n / 2;
    std::nth_element(neighborhood.begin(), neighborhood.begin() + mid, neighborhood.end());
    return neighborhood[mid];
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
