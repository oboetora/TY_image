//This is the code for pipeline of Track detection, ImageLoading, Clustering, SurfaceDetection, Deconvolution, 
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

#include "TH1F.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TTree.h"



int width = 640;
int height = 512;
int depth = 573;
float xpitch = 0.27f;
float ypitch = 0.27f;
float zpitch = 0.72f;

//parameters for deconvolution
double epsilon = 1.0e-23; // Deconvolutionの収束条件
double gamma = 0.1; // Winnerフィルタのパラメータ
double signalSpectol = 4000;
double default_a = 2.78605;
double a = 3.0;
double gaussian_filter_sigma = 1.0; // ガウシアンフィルタのσ
int filter_size = 5; // ガウシアンフィルタのサイズ

float threshold = 0.1f;


std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\58\\Basic_Preparation_ZSC\\BGDIFF";
std::string kernelDir = "G:\\PSF\\sample_small";
std::string noiseDir = "G:\\Deconvolution\\NoisePattern\\Basic_Preparation_ZSC\\BGDIFF\\";
// std::string inputDir = kernelDir;
std::string option = "epsilon_1.0e-23_noiseImage_threshold_0.1";

void ZeroClear(ImageND& input, float threshold);
void BackgroundClear(ImageND& input);
void NormalizeImage(ImageND& input);
void NormalizeImageSum1(ImageND& input);
void ShiftCenter(ImageND& input);


void main(int argc, char* argv[]) {
    //まずは画像をロード******************************************************************
    ImageND input(width, height, depth);
    loadImageAuto(inputDir, input, 8, true);

    ImageND topImage = crop(input, 0, 0, 0, width, height, depth / 2);
    ImageND bottomImage = crop(input, 0, 0, depth / 2, width, height, depth / 2);

    //分割した画像をそれぞれ既定のサイズまで拡張**********************************************
    int cd = 256;
    int cw = 512;
    int ch = 512;
    int x0 = (cw - width) / 2;
    int y0 = (ch - height) / 2;
    int z0 = (cd - depth / 2) / 2;

    ImageND expandedTop = crop(topImage, -x0, -y0, -z0, cw, ch, cd);
    ImageND expandedBottom = crop(bottomImage, -x0, -y0, -z0, cw, ch, cd);


    //PSFのロード、ゼロクリア、シフト**********************************************
    int kw = 10, kh = 12, kd = 30;
    ImageND kernel(kw, kh, kd);
    loadImageAuto(kernelDir, kernel, 8, false);

    BackgroundClear(kernel);

    // カーネルのサイズを画像サイズに合わせる
    int kx0 = (cw - kw) / 2;
    int ky0 = (ch - kh) / 2;
    int kz0 = (cd - kd) / 2;
    ImageND kernelResized= crop(kernel, 0,0,0, cw, ch, cd);

    //中央が0,0,0に来るようにシフト
    std::vector<Cluster> clst = Clustering(kernel, 6.0f/255.0f, CLST_DFS);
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


    //カーネルの総和を１にノーマライズ
    NormalizeImageSum1(kernel);

    //デコンボリューション
    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;
    std::cout << "Input image size: " << expandedTop.width << "x" << expandedTop.height << "x" << expandedTop.depth << std::endl;



    ImageND noiseImage(width, height, depth);
    loadImageAuto(noiseDir, noiseImage, 8, true);
    ImageND croppedNoise = crop(noiseImage, x0, y0, z0, cw, ch, cd);

    ImageND recon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedTop, kernelResized, epsilon, croppedNoise, signalSpectol);
    std::cout << "Deconvolution completed" << std::endl;
    //後処理
    //負の値をゼロクリア
    ZeroClear(recon, 0.0f);
    
    std::cout << "Zero Clear finished" << std::endl;
    //0~1に正規化
    NormalizeImage(recon);
    NormalizeImage(expandedTop);
    
    std::cout << "Normalize finished" << std::endl;


    makeDirectory(inputDir + "\\" + option + "\\top\\deconv" );
    saveImageAuto(inputDir +  "\\" + option + "\\top\\deconv" , recon, 32, true);
    makeDirectory(inputDir +  "\\" + option + "\\top\\cropped" );
    saveImageAuto(inputDir +  "\\" + option + "\\top\\cropped" , expandedTop, 32, true);


    std::vector<Cluster> topclusters = Clustering(recon, threshold, CLST_DFS);
    makeDirectory(inputDir + "\\" + option + "\\top\\cluster");
    SaveClusters(topclusters, inputDir + "\\" + option + "\\top\\cluster\\top_clusters.clst");

    std::cout << topclusters.size() << std::endl;

    TH1F *hist = new TH1F("hist","",100, 0, 100);
    for(int i = 0;i < topclusters.size();i++){
        hist->Fill(topclusters[i].getSize());
    }
    TCanvas *c1 = new TCanvas("c1","",500,500);
    hist->Draw("hist");
    std::string filename = inputDir + "\\" + option + "\\top\\clustersize.pdf";
    c1->Print(filename.c_str());
    // std::vector<Cluster> bottomclusters = Clustering(bottomImage, threshold, CLST_DFS);

    // std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

    // SaveClusters(topclusters, outputDir + "/top_clusters.clst");
    // SaveClusters(bottomclusters, outputDir + "/bottom_clusters.clst");

    
}

void NormalizeImage(ImageND& input){
    //0~1に正規化
    float maxVal = 0.0f;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if(input.at(x, y, z) > maxVal) {
                    maxVal = input.at(x, y, z);
                }
            }
        }
    }
    std::cout << "Max value: " << maxVal << std::endl;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                input.at(x, y, z) /= maxVal;
            }
        }
    }
}


void NormalizeImageSum1(ImageND& input){
    double sum = 0.0f;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                sum += input.at(x, y, z);
            }
        }
    }
    std::cout << "Sum: " << sum << std::endl;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                input.at(x, y, z) /= static_cast<float>(sum);
            }
        }
    }
}
void ZeroClear(ImageND& input, float threshold){
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if(input.at(x, y, z) < threshold) {
                    input.at(x, y, z) = 0.0f;
                }
            }
        }
    }
}

void BackgroundClear(ImageND& input) {
    std::vector<float> rim;
    rim.reserve((input.width * input.height +
                 input.height * input.depth +
                 input.width * input.depth) * 2);

    // 外周画素を収集
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if (x == 0 || x == input.width-1 ||
                    y == 0 || y == input.height-1 ||
                    z == 0 || z == input.depth-1) {
                    rim.push_back(input.at(x, y, z));
                }
            }
        }
    }

    if (rim.empty()) return;

    // 背景を中央値で推定
    std::nth_element(rim.begin(), rim.begin() + rim.size()/2, rim.end());
    double background = rim[rim.size()/2];
    std::cout << "Estimated background: " << background << std::endl;

    // 背景を引いて、負値は0にクリップ
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                float v = input.at(x, y, z) - (float)background;
                if (v < 0.0f) v = 0.0f;
                input.at(x, y, z) = v;
            }
        }
    }
}
