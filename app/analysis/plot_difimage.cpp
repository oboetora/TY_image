#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"

#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"
#include "Image/Filter.h"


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

#include <iostream>
#include <vector>
#include <fstream>
#include <string>

#include <cstddef>   // for std::size_t
#include <algorithm> // for std::sort, std::nth_element
#include <numeric>   // for std::accumulate
#include <stdexcept> // for std::out_of_range
#include <algorithm>
#include <numeric>
#include <span>
#include <omp.h> // Include OpenMP header

std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\0";
int width = 640;
int height = 512;
int depth = 573;

ImageND DiffImage(ImageND img1, ImageND img2){
    if(img1.width != img2.width || img1.height != img2.height || img1.depth != img2.depth){
        throw std::invalid_argument("Image dimensions do not match for DiffImage.");
    }

    ImageND diff(img1.width, img1.height, img1.depth);

    size_t N = img1.width * img1.height * img1.depth;

    for(int d = 0;d < img1.depth;d++){
        for(int y = 0;y<img1.height;y++){
            for(int x = 0;x<img1.width;x++){
                diff.at(x,y,d) = std::pow(img1.at(x,y,d) - img2.at(x,y,d), 2.0);
            }
        }
    }
    return diff;
}

int main(int argc, char* argv[]) {
    //画像を読み込み
    ImageND img(width, height, depth);
    // loadImageAuto(inputDir + "\\Basic_Preparation_ZSC\\FFC\\", img, 32, false);
    loadImageAuto("G:\\Scanning\\D2023_M3_pl002_re_rescan\\58\\Basic_Preparation_ZSC\\FFC", img, 32, true);
    // std::cout << inputDir + "\\Basic_Preparation_ZSC\\FFC\\ Loaded." << std::endl;
    for(int d = 0; d < depth-1; d+=1){

        ImageND slice1 = img.crop(0, 0, d, img.width, img.height, 1);
        ImageND slice2 = img.crop(0, 0, d+1, img.width, img.height, 1);
        ImageND diff = DiffImage(slice1, slice2);

        std::string outputDir = inputDir + "\\Analysis\\DiffImage\\";
        makeDirectory(outputDir);
        saveImageAuto(outputDir + "\\diff_" + std::to_string(d) + "_"
                        + std::to_string(d+1) + ".raw", diff, 32, false);
    }
    return 0;
}