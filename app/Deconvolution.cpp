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


std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\58\\Basic_Preparation_ZSC\\BGDIFF\\";
std::string kernelDir = "G:\\PSF\\sample\\";

void main(int argc, char* argv[]) {

    ImageND input(width, height, depth);
    loadImageAuto(inputDir, input, 8, true);

    int cw = 256, ch = 256, cd = 256;
    int x0 = (input.width - cw) / 2;
    int y0 = (input.height - ch) / 2;
    int z0 =0;

    ImageND topImage = crop(input, x0, y0, z0, cw, ch, cd);

    saveImageAuto(inputDir + "\\cropped", topImage, 8, true);


    std::cout << __LINE__ << std::endl;
    int kw = 12, kh = 12, kd = 40;

    ImageND kernel(kw, kh, kd);
    loadImageAuto(kernelDir, kernel, 8, false);
    // カーネルのサイズを画像サイズに合わせる
    ImageND kernelResized(cw, ch, cd);
    std::cout << __LINE__ << std::endl;

    for(int z = 0; z < cd; ++z){
        for(int y = 0; y < ch; ++y){
            for(int x = 0; x < cw; ++x){
                if(x < kw && y < kh && z < kd) {
                    if(kernel.at(x, y, z) < 4.0f/256.0f) {
                        kernelResized.at(x, y, z) = 0.0f; // ゼロクリア
                    }else{
                        kernelResized.at(x, y, z) = kernel.at(x, y, z);
                    }
                }else{
                    kernelResized.at(x, y, z) = 0.0f; // パディング
                }
            }
        }
    }

    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;
    std::cout << "Input image size: " << topImage.width << "x" << topImage.height << "x" << topImage.depth << std::endl;



    ImageND recon = NRMatrix::deconvolve3D_Winner(topImage, kernelResized, 1.0e-10, 0.001);//1.0e-5 + 0.01は結構いい感じ


    saveImageAuto(inputDir + "\\deconv", recon, 32, true);
}