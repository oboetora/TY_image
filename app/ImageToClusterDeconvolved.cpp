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



int width = 1280;
int height = 1024;
int depth = 800;
float xpitch = 0.27f;
float ypitch = 0.27f;
float zpitch = 0.72f;

//parameters for deconvolution
double epsilon = 1.0e-23; // Deconvolutionの収束条件
double gamma = 0.1; // Winnerフィルタのパラメータ
double signalSpectol = 6000;
double default_a = 2.78605;
double a = 3.0;
double gaussian_filter_sigma = 1.0; // ガウシアンフィルタのσ
int filter_size = 5; // ガウシアンフィルタのサイズ

float threshold = 0.15f;


// std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\58\\Basic_Preparation_ZSC\\FFC";
std::string outputDir= "G:\\Scanning\\D2023_M3_pl002_re_rescan\\Deconv_100average_singlePSF_test\\58";
std::string kernelDir = "G:\\PSF\\RepeatMeasure\\sample1_Center_100nmpitch\\Average\\extractedPSF\\0\\pitch720nm";
std::string noiseDir = "G:\\Deconvolution\\NoisePattern\\Basic_Preparation_ZSC\\FFC\\";
// std::string inputDir = kernelDir;
std::string option = "Deconv_tracking_test";

void ZeroClear(ImageND& input, float threshold);
void BackgroundClear(ImageND& input);
void NormalizeImage(ImageND& input);
void NormalizeImageSum1(ImageND& input);
void ShiftCenter(ImageND& input);


void main(int argc, char* argv[]) {
    int cd = 400;
    int cw = 1280;
    int ch = 1024;
    int x0 = (cw - width) / 2;
    int y0 = (ch - height) / 2;
    int z0 = (cd - depth / 2) / 2;
//PSFのロード、ゼロクリア、シフト**********************************************
    int kw = 15, kh = 15, kd = 28;
    ImageND kernel(kw, kh, kd);
    loadImageAuto(kernelDir, kernel, 32, false);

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

    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;



    ImageND noiseImage(width, height, depth);
    loadImageAuto(noiseDir, noiseImage, 32, true);
    ImageND croppedNoise(cw,ch,cd);
    cropInPlace(noiseImage, croppedNoise, x0,y0,z0);
    invert(croppedNoise);

    MatDoub m3FFTKernel_speq(kernelResized.depth,2*kernelResized.height,0.0);
    MatDoub m3FFTNoise_speq(croppedNoise.depth, 2*croppedNoise.height, 0.0);
    
    Mat3DDoub m3FFTKernel = NRMatrix::imageNDToMat3DDoub(kernelResized);
    Mat3DDoub m3FFTNoise = NRMatrix::imageNDToMat3DDoub(croppedNoise);

    std::cout << "FFT ongoing..." << std::endl;
    std::cout << "kernel FFT..." << std::endl;

    // Timer timer;
    // Timer::Time KernelFFTStart = timer.GetTime();
    // rlft3(m3FFTKernel, m3FFTKernel_speq, 1);
    // Timer::Time KernelFFTEnd = timer.GetTime();
    // double duration_s = Timer::GetDurationSeconds(KernelFFTStart, KernelFFTEnd);
    // std::cout << "FFT took time; " << duration_s << " sec" << std::endl;

    // std::cout << "done." << std::endl;
    // std::cout << "Noise FFT..." << std::endl;
    // rlft3(m3FFTNoise, m3FFTNoise_speq, 1);
    // std::cout << "done." << std::endl;


    for (int idx = 0; idx < 1; ++idx) {
        ImageND kernel_copy = kernelResized; // コピーを作成
        ImageND noise_copy = croppedNoise;
        std::cout << "Processing index " << idx << std::endl;

        // まずは画像をロード******************************************************************
        std::string inputDir  = "G:\\Scanning\\D23_M3_pl002_10bit\\" 
                              + std::to_string(idx) 
                              + "\\Output\\FFC_ZSC";
        std::string outputDir = "G:\\Scanning\\D23_M3_pl002_10bit\\PreviousAlgorithm\\" 
                              + std::to_string(idx);

        makeDirectory(outputDir);
        
        ImageND input(width, height, depth);
        loadImageAuto(inputDir, input, 32, true);
        invert(input);

        ImageND topImage    = crop(input, 0, 0, 0, width, height, depth / 2);
        ImageND bottomImage = crop(input, 0, 0, depth / 2, width, height, depth / 2);

        //分割した画像をそれぞれ既定のサイズまで拡張**********************************************
        

        ImageND expandedTop = crop(topImage, -x0, -y0, -z0, cw, ch, cd);
        ImageND expandedBottom = crop(bottomImage, -x0, -y0, -z0, cw, ch, cd);

        std::cout << "Input image size: " << expandedTop.width << "x" << expandedTop.height << "x" << expandedTop.depth << std::endl;

        
        Timer timer;
        Timer::Time DeconvStart = timer.GetTime();

        // ImageND toprecon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedTop, kernelResized, epsilon, croppedNoise, signalSpectol);
        // ImageND toprecon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedTop, m3FFTKernel, epsilon, m3FFTNoise, signalSpectol);
        // ImageND bottomrecon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedBottom, m3FFTKernel, epsilon, m3FFTNoise, signalSpectol);
        ImageND toprecon = NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(expandedTop, kernel_copy, epsilon, noise_copy, signalSpectol);
        ImageND bottomrecon = NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(expandedBottom, kernel_copy, epsilon, noise_copy, signalSpectol);
        Timer::Time DeconvEnd = timer.GetTime();
        double duration_s = Timer::GetDurationSeconds(DeconvStart, DeconvEnd);
        std::cout << "loadImage took time; " << duration_s << " sec" << std::endl;
        std::cout << "Deconvolution completed" << std::endl;
        //後処理
        

        //0~1に正規化
        NormalizeImage(toprecon);
        NormalizeImage(bottomrecon);
        NormalizeImage(expandedTop);
        NormalizeImage(expandedBottom);
        std::cout << "Normalize finished" << std::endl;

        //0.1以下の値をゼロクリア
        ZeroClear(toprecon, 0.1f);
        ZeroClear(bottomrecon, 0.1f);
        
        std::cout << "Zero Clear finished" << std::endl;
        
        //弱いメディアンフィルタ
        medianFilter(toprecon, 3);
        medianFilter(bottomrecon, 3);

        std::cout << "padding" << std::endl;
        ImageND originaltop = crop(expandedTop, 0,0,z0,cw,ch,depth/2);
        ImageND expandedtoprecon = crop(toprecon,0,0,z0,cw, ch, depth/2);
        ImageND originalbottom = crop(expandedBottom, 0,0,z0,cw,ch,depth/2);
        ImageND expandedbottomrecon = crop(bottomrecon, 0, 0, z0, cw, ch, depth/2);

        makeDirectory(outputDir + "\\deconv\\top\\" );
        saveImageAuto(outputDir + "\\deconv\\top\\" , expandedtoprecon, 32, true);
        makeDirectory(outputDir + "\\cropped\\top\\" );
        // saveImageAuto(outputDir + "\\cropped\\top\\" , originaltop, 32, true);
        makeDirectory(outputDir + "\\deconv\\bottom\\" );
        saveImageAuto(outputDir + "\\deconv\\bottom\\" , expandedbottomrecon, 32, true);
        makeDirectory(outputDir + "\\cropped\\bottom\\" );
        // saveImageAuto(outputDir + "\\cropped\\bottom\\" , originalbottom, 32, true);
        

        std::vector<Cluster> topclusters = Clustering(toprecon, threshold, CLST_DFS);
        std::vector<Cluster> bottomclusters = Clustering(bottomrecon, threshold, CLST_DFS);
        makeDirectory(outputDir);
        makeDirectory(outputDir + "\\cluster");
        SaveClusters(topclusters, outputDir + "\\top_clusters.clst");
        SaveClusters(bottomclusters, outputDir + "\\bottom_clusters.clst");

        std::cout << topclusters.size() << std::endl;
        std::cout << bottomclusters.size() << std::endl;

        
        // std::vector<Cluster> bottomclusters = Clustering(bottomImage, threshold, CLST_DFS);

        // std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

        // SaveClusters(topclusters, outputDir + "/top_clusters.clst");
        // SaveClusters(bottomclusters, outputDir + "/bottom_clusters.clst");
    }
    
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
