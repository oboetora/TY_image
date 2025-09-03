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

#include "TH1F.h"
#include "TH2D.h"
#include "TFile.h"
#include "TTree.h"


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
double epsilon = 1.0e-20; // Deconvolutionの収束条件
double gamma = 0.01; // Winnerフィルタのパラメータ
double gaussian_filter_sigma = 1.0; // ガウシアンフィルタのσ
int filter_size = 5; // ガウシアンフィルタのサイズ


std::string inputDir = "C:\\Scanning\\Calibration\\FFC\\2025_08_07\\point3\\Basic_Preparation_ZSC\\BGDIFF\\";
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


    

    
    //カーネルの平滑化
    // kernelResized = gaussianFilter(kernelResized, filter_size, gaussian_filter_sigma);
    


    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;
    std::cout << "Input image size: " << topImage.width << "x" << topImage.height << "x" << topImage.depth << std::endl;

    ImageND recon = NRMatrix::deconvolve3D_Winner(topImage, kernelResized, epsilon, gamma);//1.0e-5 + 0.01は結構いい感じ


    //フーリエ変換し、マグニチュードをTH1Dにプロット、保存

    ImageND FFT_input = NRMatrix::fft3D(topImage);
    ImageND FFT_kernel = NRMatrix::fft3D(kernelResized);
    ImageND FFT_recon = NRMatrix::fft3D(recon);

    TH1F* h_input_mag = new TH1F("h_input_mag", "Input FFT Magnitude;Frequency;Magnitude", 1000, 0, 1000);
    for(int z = 0; z < FFT_input.depth; ++z){
        for(int y = 0; y < FFT_input.height; ++y){
            for(int x = 0; x < FFT_input.width/2; x += 2){
                float real = FFT_input.at(2 * x, y, z);
                float imag = FFT_input.at(2 * x + 1, y, z);
                float mag = std::sqrt(real * real + imag * imag);
                float freq = std::sqrt(2*x*2*x + y*y + z*z);
                h_input_mag->Fill(freq, mag);
            }
        }
    }

    TH1F* h_kernel_mag = new TH1F("h_kernel_mag", "Kernel FFT Magnitude;Frequency;Magnitude", 1000, 0, 1000);
    for(int z = 0; z < FFT_kernel.depth; ++z){
        for(int y = 0; y < FFT_kernel.height; ++y){
            for(int x = 0; x < FFT_kernel.width/2; x += 2){
                float real = FFT_kernel.at(2 * x, y, z);
                float imag = FFT_kernel.at(2 * x + 1, y, z);
                float mag = std::sqrt(real * real + imag * imag);
                float freq = std::sqrt(x*x + y*y + z*z);
                h_kernel_mag->Fill(freq, mag);
            }
        }
    }

    TH1F* h_recon_mag = new TH1F("h_recon_mag", "Reconstructed FFT Magnitude;Frequency;Magnitude", 1000, 0, 1000);
    for(int z = 0; z < FFT_recon.depth; ++z){
        for(int y = 0; y < FFT_recon.height; ++y){
            for(int x = 0; x < FFT_recon.width/2; x += 2){
                float real = FFT_recon.at(2 * x, y, z);
                float imag = FFT_recon.at(2 * x + 1, y, z);
                float mag = std::sqrt(real * real + imag * imag);
                float freq = std::sqrt(x*x + y*y + z*z);
                h_recon_mag->Fill(freq, mag);
            }
        }
    }

    TFile* f = new TFile((inputDir + "\\fft_magnitude.root").c_str(), "RECREATE");
    h_input_mag->Write();
    h_kernel_mag->Write();
    h_recon_mag->Write();
    f->Close();
    delete f;
    delete h_input_mag;
    delete h_kernel_mag;
    delete h_recon_mag;

}