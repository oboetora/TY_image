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

std::string inputDirroot = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\";
int width = 640;
int height = 512;
int depth = 573;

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

ImageND PhaseCorrection(ImageND img1, ImageND img2){
    //位相相関法によるシフト量の計算
        Mat3DDoub m2fftimg1 = NRMatrix::imageNDToMat3DDoub(img1);
        Mat3DDoub m2fftimg2 = NRMatrix::imageNDToMat3DDoub(img2);
        
        MatDoub m2fftimg1_speq(1, 2*img1.height, 0.0);
        MatDoub m2fftimg2_speq(1, 2*img2.height, 0.0);
        rlft3(m2fftimg1, m2fftimg1_speq, 1);
        rlft3(m2fftimg2, m2fftimg2_speq, 1);

        //相互相関の計算
        Mat3DDoub m2crosspower(1, img1.height, img1.width);
        for(int y = 0; y < img1.height; y++){
            for(int x = 0; x < img1.width/2; x+=1){
                double real1 = m2fftimg1[0][y][2*x];
                double imag1 = m2fftimg1[0][y][2*x+1];
                double real2 = m2fftimg2[0][y][2*x];
                double imag2 = -m2fftimg2[0][y][2*x+1]; //共役
                double mag = std::sqrt(real1*real1 + imag1*imag1) * std::sqrt(real2*real2 + imag2*imag2);
                if(mag < 1e-10) mag = 1e-10; //ゼロ割り防止
                m2crosspower[0][y][2*x] = (real1*real2 - imag1*imag2) / mag;
                m2crosspower[0][y][2*x+1] = (real1*imag2 + imag1*real2) / mag;
            }
        }
        //逆変換
        MatDoub m2fftcrosspower_speq(1, 2*m2crosspower.dim2(), 0.0);
        rlft3(m2crosspower, m2fftcrosspower_speq, -1);
        ImageND crosscorr = NRMatrix::mat3DDoubToImageND(m2crosspower);
        return crosscorr;
}

int main(int argc, char* argv[]){

    for(int i = 0;i < 99; i++){
        //画像を読み込み
        std::string inputDir = inputDirroot + std::to_string(i);
        ImageND img(width, height, depth);
        loadImageAuto(inputDir + "\\Basic_Preparation_ZSC\\FFC", img, 32, true);

        #pragma omp parallel for
        for(int d = 0; d < depth-1; d+=1){

            ImageND slice1 = img.crop(0, 0, d, 512, img.height, 1);
            ImageND slice2 = img.crop(0, 0, d+1, 512, img.height, 1);

            

            
            //位相相関法によるシフト量の計算
            Mat3DDoub m2fftslice1 = NRMatrix::imageNDToMat3DDoub(slice1);
            Mat3DDoub m2fftslice2 = NRMatrix::imageNDToMat3DDoub(slice2);
            
            MatDoub m2fftslice1_speq(1, 2*slice1.height, 0.0);
            MatDoub m2fftslice2_speq(1, 2*slice2.height, 0.0);
            rlft3(m2fftslice1, m2fftslice1_speq, 1);
            rlft3(m2fftslice2, m2fftslice2_speq, 1);

            //相互相関の計算
            Mat3DDoub m2crosspower(1, slice1.height, slice1.width);
            for(int y = 0; y < slice1.height; y++){
                for(int x = 0; x < slice1.width/2; x+=1){
                    double real1 = m2fftslice1[0][y][2*x];
                    double imag1 = m2fftslice1[0][y][2*x+1];
                    double real2 = m2fftslice2[0][y][2*x];
                    double imag2 = -m2fftslice2[0][y][2*x+1]; //共役
                    double mag = std::sqrt(real1*real1 + imag1*imag1) * std::sqrt(real2*real2 + imag2*imag2);
                    if(mag < 1e-10) mag = 1e-10; //ゼロ割り防止
                    m2crosspower[0][y][2*x] = (real1*real2 - imag1*imag2) / mag;
                    m2crosspower[0][y][2*x+1] = (real1*imag2 + imag1*real2) / mag;
                }
            }
            //逆変換
            MatDoub m2fftcrosspower_speq(1, 2*m2crosspower.dim2(), 0.0);
            rlft3(m2crosspower, m2fftcrosspower_speq, -1);
            ImageND crosscorr = NRMatrix::mat3DDoubToImageND(m2crosspower);
            //wrap around
            shift(crosscorr, static_cast<float>(crosscorr.width/2.0f), static_cast<float>(crosscorr.height/2.0f), 0.0f);
            std::string outputDir = inputDir + "\\Analysis\\PhaseCorrection\\";
            makeDirectory(outputDir);
            saveImageAuto(outputDir + "frame_"+std::to_string(d)+".raw", crosscorr, 32, true);
        }
    }
    
    return 0;
}