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


std::string inputDir = "G:\\Deconvolution\\Sample0\\LensLayer\\18";
std::string calibrationDir = "C:\\Scanning\\Calibration\\FFC\\2025_08_07";

int width = 1280;
int height = 1024;
int depth = 700;



int main(int argc, char* argv[]) {
    std::string inputDir_num = inputDir;
    std::string outputDir = inputDir_num + "\\Basic_Preparation_ZSC";
    std::string outputDir_FFC = outputDir + "\\FFC";
    std::string outputDir_BGDIFF = outputDir + "\\BGDIFF";

    // Load image
    ImageND img(width, height, depth);
    loadImageAuto(inputDir_num, img, 8, false);

    // Apply flat-field correction
    // apply_linear_ffc(img, calibrationDir + "\\gain.raw", calibrationDir + "\\offset.raw");
    for(int i = 0;i < img.depth; ++i){
        ImageND slice = img.crop(0, 0, i, img.width, img.height, 1);
        apply_linear_ffc(slice, calibrationDir + "\\gain.raw", calibrationDir + "\\offset.raw");
        for(int y = 0; y < img.height; ++y){
            for(int x = 0; x < img.width; ++x){
                img.at(x, y, i) = slice.at(x, y, 0);
            }
        }
    }

    // Save FFC image
    makeDirectory(outputDir);
    makeDirectory(outputDir_FFC);
    saveImageAuto(outputDir_FFC, img, 32, false);


    return 0;
}
