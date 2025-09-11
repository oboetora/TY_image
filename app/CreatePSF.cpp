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
#include <cmath>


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
ImageND downsample3D(const ImageND& input, double scaleX, double scaleY, double scaleZ);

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

    std::string psfDir = AverageDir + "\\extractedPSF\\0";
    makeDirectory(psfDir + "\\pitch100nm");
    saveImageAuto(psfDir + "\\pitch100nm", psfImage, 32, false);

    double xscale = 1.0;
    double yscale = 1.0;
    double zscale = 0.70 / 0.1;
    
    ImageND downsampledPSF = downsample3D(psfImage, xscale, yscale, zscale);

    //インバート
    invert(downsampledPSF);

    //背景除去**************************************************************
    int downscaledwidth = downsampledPSF.width;
    int downscaledheight = downsampledPSF.height;
    int downscaleddepth = downsampledPSF.depth;

    float BGpixelrate = 0.1;

    int BGareawidth = downscaledwidth*BGpixelrate/2.0;
    int BGareaheight = downscaledheight*BGpixelrate/2.0;
    int BGareadepth = downscaleddepth*BGpixelrate/2.0;

    // 背景候補ボクセルを格納するベクトル
    std::vector<float> bgValues;
    bgValues.reserve(downscaledwidth * downscaledheight * downscaleddepth * 0.1); // ざっくり確保

    for (int z = 0; z < downscaleddepth; ++z) {
        for (int y = 0; y < downscaledheight; ++y) {
            for (int x = 0; x < downscaledwidth; ++x) {
                bool isBorderX = (x < BGareawidth) || (x >= downscaledwidth - BGareawidth);
                bool isBorderY = (y < BGareaheight) || (y >= downscaledheight - BGareaheight);
                bool isBorderZ = (z < BGareadepth) || (z >= downscaleddepth - BGareadepth);

                if (isBorderX || isBorderY || isBorderZ) {
                    bgValues.push_back(downsampledPSF.at(x, y, z));
                    std::cout << downsampledPSF.at(x,y,z)<< std::endl;
                }
            }
        }
    }

    // 背景値を計算（平均）
    double bgLevel = 0.0;
    if (!bgValues.empty()) {
        size_t mid = bgValues.size() / 2;
        std::nth_element(bgValues.begin(), bgValues.begin() + mid, bgValues.end());
        bgLevel = bgValues[mid]; // 中央値
        std::cout << bgLevel << std::endl;
    }

    // 背景を全体から減算（負値は0に丸める）
    for (int z = 0; z < downscaleddepth; ++z) {
        for (int y = 0; y < downscaledheight; ++y) {
            for (int x = 0; x < downscaledwidth; ++x) {
                float& val = downsampledPSF.at(x, y, z);
                val = std::max(0.0f, val - static_cast<float>(bgLevel));
                downsampledPSF.at(x,y,z) = val;
            }
        }
    }


    std::string downsampledpsfDir = psfDir + "\\pitch720nm";
    makeDirectory(downsampledpsfDir);
    saveImageAuto(downsampledpsfDir, downsampledPSF, 32, false);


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



// 3Dダウンサンプリング関数
// scaleX, scaleY, scaleZ: 出力ボクセルサイズ / 入力ボクセルサイズ
ImageND downsample3D(const ImageND& input, double scaleX, double scaleY, double scaleZ)
{
    // 出力サイズ
    int outW = std::max(1, static_cast<int>(std::round(input.width / scaleX)));
    int outH = std::max(1, static_cast<int>(std::round(input.height / scaleY)));
    int outD = std::max(1, static_cast<int>(std::round(input.depth / scaleZ)));

    ImageND output(outW, outH, outD);
    output.clear();

    for(int z = 0; z < outD; ++z) {
        // 入力で対応する範囲
        double z_start = z * scaleZ;
        double z_end   = (z+1) * scaleZ;

        int z0 = static_cast<int>(std::floor(z_start));
        int z1 = static_cast<int>(std::ceil(z_end));

        for(int y = 0; y < outH; ++y) {
            double y_start = y * scaleY;
            double y_end   = (y+1) * scaleY;

            int y0 = static_cast<int>(std::floor(y_start));
            int y1 = static_cast<int>(std::ceil(y_end));

            for(int x = 0; x < outW; ++x) {
                double x_start = x * scaleX;
                double x_end   = (x+1) * scaleX;

                int x0 = static_cast<int>(std::floor(x_start));
                int x1 = static_cast<int>(std::ceil(x_end));

                double sum = 0.0;
                double weight_sum = 0.0;

                for(int zi = z0; zi < z1; ++zi) {
                    if(zi < 0 || zi >= input.depth) continue;
                    double wz = std::min(zi+1.0, z_end) - std::max(zi*1.0, z_start);
                    for(int yi = y0; yi < y1; ++yi) {
                        if(yi < 0 || yi >= input.height) continue;
                        double wy = std::min(yi+1.0, y_end) - std::max(yi*1.0, y_start);
                        for(int xi = x0; xi < x1; ++xi) {
                            if(xi < 0 || xi >= input.width) continue;
                            double wx = std::min(xi+1.0, x_end) - std::max(xi*1.0, x_start);

                            double w = wx * wy * wz;
                            sum += input.at(xi, yi, zi) * w;
                            weight_sum += w;
                        }
                    }
                }
                if (weight_sum > 1e-12) {
                    output.at(x, y, z) = static_cast<float>(sum / weight_sum);
                } else {
                    output.at(x, y, z) = 0.0f; // デフォルト値を設定
                }
            }
        }
    }

    return output;
}