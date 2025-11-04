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
int depth = 600;
float xpitch = 0.27f;
float ypitch = 0.27f;
float zpitch = 0.5f;

//parameters for deconvolution
double epsilon = 1.0e-23; // Deconvolutionの収束条件
double gamma = 0.1; // Winnerフィルタのパラメータ
double signalSpectol = 10000;
double default_a = 2.78605;
double a = 3.0;
double gaussian_filter_sigma = 1.0; // ガウシアンフィルタのσ
int filter_size = 5; // ガウシアンフィルタのサイズ


std::string inputDir = "G:\\Deconvolution\\LowExpTime\\Sample0_HighEXPTime\\Basic_Preparation_ZSC\\FFC";
std::string kernelDir = "G:\\PSF\\RepeatMeasure\\sample1_Center_100nmpitch\\Average\\extractedPSF\\0\\pitch500nm";
std::string noiseDir = "G:\\Deconvolution\\NoisePattern\\Basic_Preparation_ZSC\\FFC\\";
std::string option = "SignalSpec_10000";


void ZeroClear(ImageND& input, float threshold);
void BackgroundClear(ImageND& input);
void NormalizeImage(ImageND& input);
void NormalizeImageSum1(ImageND& input);
void ShiftCenter(ImageND& input);


void main(int argc, char* argv[]) {
    
    
    int cd = 512;
    int cw = 512;
    int ch = 512;
    int x0 = (cw - width) / 2;
    int y0 = (ch - height) / 2;
    int z0 = (cd - depth) / 2;

    int kw = 15, kh = 15, kd = 40; 
    ImageND kernel(kw, kh, kd);
    loadImageAuto(kernelDir, kernel, 32, true);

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



    ImageND noiseImage(width, height, depth);
    loadImageAuto(noiseDir, noiseImage, 32, true);
    ImageND croppedNoise = crop(noiseImage, x0, y0, z0, cw, ch, cd);
    invert(croppedNoise);




    // ImageND recon = NRMatrix::deconvolve3D_Winner_NoiseImage(topImage, kernelResized, epsilon, croppedNoise, signalSpectol);
    // ImageND recon = NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(topImage, kernelResized, epsilon, croppedNoise, signalSpectol);

    // ImageND recon = NRMatrix::deconvolve


    // ImageND recon = NRMatrix::deconvolve3D_Winner_SNModel(topImage, kernelResized, epsilon, model);
    
    Mat3DDoub m3FFTKernel = NRMatrix::imageNDToMat3DDoub(kernelResized);
    Mat3DDoub m3FFTNoise = NRMatrix::imageNDToMat3DDoub(croppedNoise);

    std::cout << "FFT ongoing..." << std::endl;
    std::cout << "kernel FFT..." << std::endl;
    // rlft3(m3FFTKernel, m3FFTKernel_speq, 1);
    std::cout << "done." << std::endl;
    std::cout << "Noise FFT..." << std::endl;
    // rlft3(m3FFTNoise, m3FFTNoise_speq, 1);
    std::cout << "done." << std::endl;


    for (int idx = 0; idx < 1; ++idx) {
        std::cout << "Processing index " << idx << std::endl;

        // まずは画像をロード******************************************************************
        std::string inputDir  = "G:\\Deconvolution\\LowExpTime\\Sample0\\Basic_Preparation_ZSC\\FFC";
        std::string outputDir = "G:\\Deconvolution\\LowExpTime\\Sample0\\Deconvolution"+ option + "\\" ;


        
        ImageND input(width, height, depth);
        loadImageAuto(inputDir, input, 32, true);
        invert(input);

        ImageND croppedImage    = crop(input, 0, 0, 0, width, height, depth);

        //分割した画像をそれぞれ既定のサイズまで拡張**********************************************
        ImageND expanded_croppedImage = crop(croppedImage, -x0, -y0, -z0, cw, ch, cd);

        // ImageND expanded_cropped_recon_image = NRMatrix::deconvolve3D_Winner_NoiseImage(expanded_croppedImage, kernelResized, epsilon, croppedNoise, signalSpectol);
        ImageND expanded_cropped_recon_image = NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(expanded_croppedImage, kernelResized, epsilon, croppedNoise, signalSpectol);
        std::cout << "Deconvolution completed" << std::endl;
        

        //0~1に正規化
        NormalizeImage(expanded_cropped_recon_image);
        NormalizeImage(expanded_croppedImage);
        std::cout << "Normalize finished" << std::endl;

        //0.1以下の値をゼロクリア
        ZeroClear(expanded_cropped_recon_image, 0.1f);
        std::cout << "Zero Clear finished" << std::endl;
        
        //弱いメディアンフィルタ
        // medianFilter(expanded_cropped_recon_image, 3);

        std::cout << "padding" << std::endl;
        ImageND original = crop(expanded_croppedImage, 0,0,z0,cw,ch,depth/2);
        ImageND expandedrecon = crop(expanded_cropped_recon_image,0,0,z0,cw, ch, depth/2);

        makeDirectory(outputDir + "\\deconv\\top\\" );
        saveImageAuto(outputDir + "\\deconv\\top\\" , expandedrecon, 32, true);
        makeDirectory(outputDir + "\\cropped\\top\\" );
        saveImageAuto(outputDir + "\\cropped\\top\\", original, 32, true);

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
