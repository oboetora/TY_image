#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"
#include "function.h"

#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/RawIOFast.h"
#include "Image/Crop.h"

#include "Image/BasicProcessing.h"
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


std::string inputDir = "G:\\PSF\\RepeatMeasure\\sample5_Center_100nmpitch";
std::string calibrationDir = "C:\\Scanning\\Calibration\\10bit\\FFC\\";
int width = 1280;
int height = 1024;
int depth = 300;

int cw = 320;
int ch = 256;
int cd = depth;

int ndata = 10;

float getMedian(ImageND& input, voxel center);
ImageND downsample3D(const ImageND& input, double scaleX, double scaleY, double scaleZ);

int main(int argc, char* argv[]) {
    ImageND gain(width,height, 1);
    loadImageAutoFast(calibrationDir + "\\gain.raw", gain, 32, false);
    ImageND offset(width ,height, 1);
    loadImageAutoFast(calibrationDir + "\\offset.raw", offset, 32, false);

    int x0 = (width - cw) / 2;
    int y0 = (height - ch) / 2;
    int z0 = (depth - cd) / 2;

    ImageND cropped_gain = crop(gain, x0, y0, 0, cw, ch, 1);
    ImageND cropped_offset = crop(offset, x0, y0, 0, cw, ch, 1);

    std::string cropped_gain_path = inputDir + "\\cropped_gain.raw";
    std::string cropped_offset_path = inputDir + "\\cropped_offset.raw";
    saveImageAuto(cropped_gain_path, cropped_gain, 32, false);
    saveImageAuto(cropped_offset_path, cropped_offset, 32, false);
    std::vector< ImageND> all_images;


    for(int n = 0; n < ndata; n++){
        std::string inputDir_num = inputDir + "\\" + std::to_string(n);
        std::string outputDir = inputDir + "\\" + std::to_string(n) + "\\Basic_Preparation_ZSC\\ZSC";
        std::cout << "Processing dataset " << n << std::endl;
        makeDirectory(outputDir);
        // Load image
        ImageND oimg(width, height, depth);
        loadImageAutoFast(inputDir_num, oimg, 8, false);
        std::cout << "Data check: " << oimg.data[0] << ", " << oimg.data[width*height*depth -1] << std::endl;
        // saveImageAuto(outputDir, oimg, 32, false);
        ImageND img(cw, ch, cd);
        cropInPlace(oimg, img, x0, y0, z0);
        Release(oimg);

        #pragma omp parallel for
        for(int i = 0;i < img.depth; ++i){
            ImageND slice(img.width, img.height, 1);
            cropInPlace(img, slice, 0, 0, i);
            apply_linear_ffc(slice, cropped_gain_path, cropped_offset_path);
            int imgsize = img.width*img.height;
            std::memcpy(img.data+imgsize*i,slice.data,imgsize*sizeof(float));

            Release(slice);
        }

        zaxis_shading_correction(img);
        // saveImageAuto(outputDir, img, 32, false);
        all_images.push_back(img);
    }

    ImageND averageImage = ImageND::getAverageImage(all_images);
    
    for(auto& image : all_images){
        Release(image);
    }

    std::string generaloutputDir = inputDir + "\\Average";
    makeDirectory(generaloutputDir);

    saveImageAuto(generaloutputDir, averageImage,32,false);
    // ImageND averageImage(width, height, depth);
    // std::string AverageDir = inputDir + "\\average";
    // loadImageAuto(AverageDir, averageImage, 32, false);

//バックグラウンド補正

//切り抜き　132, 94, 15x15
    int psfedgex = 617;
    int psfedgey = 532;
    int psfedgez = 0;
    int psfxrange = 15;
    int psfyrange = 15;
    int psfzrange = 300;

    //psfedgexはX方向の開始位置。フルサイズ画像での座標なので、cropped画像への対応
    psfedgex = psfedgex - x0;
    psfedgey = psfedgey - y0;

    std::cout << psfedgex << ", " << psfedgey << ", " << psfedgez << std::endl;
    

    voxel origin = {psfedgex, psfedgey, psfedgez, 0.0};
    voxel righttop = {psfedgex+psfxrange, psfedgey, psfedgez, 0.0};
    voxel rightbottom = {psfedgex+psfxrange, psfedgey+psfyrange, psfedgez, 0.0};
    voxel leftbottom = {psfedgex, psfedgey + psfyrange, psfedgez, 0.0};


    ImageND psfImage = crop(averageImage, psfedgex, psfedgey, psfedgez, psfxrange, psfyrange, psfzrange);

    std::string psfDir = generaloutputDir + "\\extractedPSF\\0";
    makeDirectory(psfDir + "\\pitch100nm");
    saveImageAuto(psfDir + "\\pitch100nm", psfImage, 32, false);

    double xscale = 1.0;
    double yscale = 1.0;
    double zscale = 0.50 / 0.1;
    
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
                    // std::cout << downsampledPSF.at(x,y,z)<< std::endl;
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
        // std::cout << bgLevel << std::endl;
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


    std::string downsampledpsfDir = psfDir + "\\pitch500nm";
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