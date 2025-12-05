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




std::string outputDir = "G:\\PSF\\RepeatMeasure\\PSF_data\\0\\";
int width = 15;
int height = 15;
int depth = 60;

std::vector< std::string> psfDirs = {
    "G:\\PSF\\RepeatMeasure\\sample1_Center_100nmpitch\\Average\\extractedPSF\\0\\pitch500nm",
    "G:\\PSF\\RepeatMeasure\\sample2_Center_100nmpitch\\Average\\extractedPSF\\1\\pitch500nm",
    "G:\\PSF\\RepeatMeasure\\sample3_Center_100nmpitch\\Average\\extractedPSF\\0\\pitch500nm",
    "G:\\PSF\\RepeatMeasure\\sample4_Center_100nmpitch\\Average\\extractedPSF\\0\\pitch500nm",
    "G:\\PSF\\RepeatMeasure\\sample5_Center_100nmpitch\\Average\\extractedPSF\\0\\pitch500nm",
};

int main(int argc, char* argv[]) {
    std::vector<ImageND> psfList;
    for(int i = 0;i < psfDirs.size(); i++){
        ImageND psf(width,height,depth);
        loadImageAutoFast(psfDirs[i], psf, 32, false);
        //背景除去
        BackgroundClear(psf);

        //中央シフト
        std::vector<Cluster> clst = Clustering(psf, 6.0f/255.0f, CLST_DFS);
        if(clst.size() == 0){
            std::cerr << "No cluster found in the kernel image." << std::endl;
            return 0;
        }
        point cog = clst[0].getCOG();
        std::cout << "Kernel COG: (" << cog.x << ", " << cog.y << ", " << cog.z << ")" << std::endl;
        float dx = (width / 2.0f) - cog.x;
        float dy = (height / 2.0f) - cog.y;
        // float dz = (depth / 2.0f) - cog.z;

        //ｚ方向のみプロファイルで輝度値ピークを算出
        std::vector<point> profile = clst[0].getCOGProfile();
        int maxZ = 0;
        float maxIntensity = 0.0f;
        for(int z = 0; z < profile.size(); z++){
                std::cout << "Profile at z=" << profile[z].z << ": " << profile[z].value << std::endl;

            if(profile[z].value > maxIntensity){
                maxIntensity = profile[z].value;
                maxZ = profile[z].z;
            }
        }
        float dz = (depth / 2.0f) - maxZ;


        std::cout << "Shifting kernel by (" << dx << ", " << dy << ", " << dz << ")" << std::endl;
        shift(psf, dx, dy, dz);

        //正規化
        NormalizeImageSum1(psf);

        psfList.push_back(psf);
    }

    ImageND averagePSF = ImageND::getAverageImage(psfList);
    makeDirectory(outputDir);
    saveImageAuto(outputDir, averagePSF, 32, false);

    //処理後のPSFも保存
    std::string contentdir = outputDir + "\\contents\\";
    makeDirectory(contentdir);
    for(int i = 0;i < psfList.size(); i++){
        makeDirectory(contentdir + "psf_" + std::to_string(i));
        saveImageAuto(contentdir + "psf_" + std::to_string(i) , psfList[i], 32, false);
    }

    //使用したディレクトリをテキストファイルとして保存
    std::ofstream dirFile(outputDir + "\\used_directories.txt");
    for (const auto& dir : psfDirs) {
        dirFile << dir << std::endl;
    }
    dirFile.close();

    return 0;

}