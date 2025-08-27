#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"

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


int width = 640;
int height = 512;
int depth = 572;
float xpitch = 0.27f;
float ypitch = 0.27f;
float zpitch = 0.72f;

//parameters for deconvolution
double epsilon = 1.0e-23; // Deconvolutionの収束条件
double gamma = 0.1; // Winnerフィルタのパラメータ
double gaussian_filter_sigma = 1.0; // ガウシアンフィルタのσ
int filter_size = 5; // ガウシアンフィルタのサイズ


std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\58\\Basic_Preparation_ZSC\\BGDIFF\\";
std::string kernelDir = "G:\\PSF\\sample_small\\";
// std::string inputDir = kernelDir;


void main(int argc, char* argv[]) {
    int kw = 10, kh = 12, kd = 31; //(12,12,40)or(12,12,20)
    
    ImageND input(width, height, depth);
    loadImageAuto(inputDir, input, 8, true);

    int cw = 256, ch = 256, cd = 256;
    int x0 = (input.width - cw) / 2;
    int y0 = (input.height - ch) / 2;
    int z0 =0;

    ImageND topImage = crop(input, x0, y0, z0, cw, ch, cd);

    //画像のノイズをカット
    // for(int z = 0; z < cd; ++z){
    //     for(int y = 0; y < ch; ++y){
    //         for(int x = 0; x < cw; ++x){
    //             if(topImage.at(x, y, z) < 6.0f/255.0f) {
    //                 topImage.at(x, y, z) = 0.0f; // ゼロクリア
    //             }
    //         }
    //     }
    // }


    ImageND kernel(kw, kh, kd);
    loadImageAuto(kernelDir, kernel, 8, false);

    // kernel = crop(input, 273, 242, 93, kw,kh, kd);
    makeDirectory(inputDir + "\\kernel");

    //カーネルの背景をゼロクリア
    double average_background = 0.0;
    //オリジナルカーネルの外延部の平均輝度値を計算し、全体から引く
    int npix = 0;
    for(int z = 0; z < kd; ++z){
        for(int y = 0; y < kh; ++y){
            for(int x = 0; x < kw; ++x){
                if(x >= kw - 1 || y >= kh - 1 || z >= kd - 1 || x < 1 || y < 1 || z < 1) {
                    average_background += kernel.at(x, y, z);
                    npix++;
                    std::cout << "hit" << std::endl;
                }
            }
        }
    }
    average_background /= (double) npix;
    std::cout << "Average background value: " << average_background << std::endl;
    for(int z = 0; z < kd; ++z){
        for(int y = 0; y < kh; ++y){
            for(int x = 0; x < kw; ++x){
                if(kernel.at(x, y, z) < average_background) {
                    kernel.at(x, y, z) = 0.0f; // ゼロクリア
                }else{
                    kernel.at(x, y, z) -= average_background; // 背景を引く
                }
            }
        }
    }

    // カーネルのサイズを画像サイズに合わせる
    ImageND kernelResized= crop(kernel, 0, 0, 0, cw, ch, cd);

    //中央が0,0,0に来るようにシフト
    std::vector<Cluster> clst = Clustering(kernel, 3.0f/255.0f, CLST_DFS);
    if(clst.size() == 0){
        std::cerr << "No cluster found in the kernel image." << std::endl;
        return;
    }
    point cog = clst[0].getCOG();
    std::cout << "Kernel COG: (" << cog.x << ", " << cog.y << ", " << cog.z << ")" << std::endl;
        float dx = (kw / 2.0f) - cog.x;
        float dy = (kh / 2.0f) - cog.y;
        float dz = (kd / 2.0f) - cog.z;
        std::cout << "Shifting kernel by (" << dx << ", " << dy << ", " << dz << ")" << std::endl;
        shift(kernel, dx, dy, dz);


    

    
    //平滑化
    // kernelResized = medianFilter(kernelResized, 3);
    // topImage = medianFilter(topImage, 3);
    // kernelResized = gaussianFilter(kernelResized, filter_size, gaussian_filter_sigma);
    
    makeDirectory(inputDir + "\\kernel_small_zerocut");
    saveImageAuto(inputDir + "\\kernel_small_zerocut", kernelResized, 8, false);


    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;
    std::cout << "Input image size: " << topImage.width << "x" << topImage.height << "x" << topImage.depth << std::endl;



    ImageND recon = NRMatrix::deconvolve3D_Winner(topImage, kernelResized, epsilon, gamma);//1.0e-5 + 0.01は結構いい感じ


    //後処理
    //負の値をゼロクリア
    for(int z = 0; z < recon.depth; ++z){
        for(int y = 0; y < recon.height; ++y){
            for(int x = 0; x < recon.width; ++x){
                if(recon.at(x, y, z) < 0.0f) {
                    recon.at(x, y, z) = 0.0f;
                }
            }
        }
    }
    //0~1に正規化
    float maxVal = 0.0f;
    for(int z = 0; z < recon.depth; ++z){
        for(int y = 0; y < recon.height; ++y){
            for(int x = 0; x < recon.width; ++x){
                if(recon.at(x, y, z) > maxVal) {
                    maxVal = recon.at(x, y, z);
                }
            }
        }
    }
    std::cout << "Max value: " << maxVal << std::endl;
    for(int z = 0; z < recon.depth; ++z){
        for(int y = 0; y < recon.height; ++y){
            for(int x = 0; x < recon.width; ++x){
                recon.at(x, y, z) /= maxVal;
            }
        }
    }
    maxVal = 0.0f;
    for(int z = 0; z < topImage.depth; ++z){
        for(int y = 0; y < topImage.height; ++y){
            for(int x = 0; x < topImage.width; ++x){
                if(topImage.at(x, y, z) > maxVal) {
                    maxVal = topImage.at(x, y, z);
                }
            }
        }
    }
    std::cout << "topImage Max value: " << maxVal << std::endl;
    for(int z = 0; z < topImage.depth; ++z){
        for(int y = 0; y < topImage.height; ++y){
            for(int x = 0; x < topImage.width; ++x){
                topImage.at(x, y, z) /= maxVal;
            }
        }
    }
    

    //保存
    makeDirectory(inputDir + "\\deconv_small_zerocut");
    saveImageAuto(inputDir + "\\deconv_small_zerocut", recon, 32, true);
    makeDirectory(inputDir + "\\cropped_zerocut");
    saveImageAuto(inputDir + "\\cropped_zerocut", topImage, 32, true);
}