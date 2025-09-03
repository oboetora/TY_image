#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"

#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"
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


int main(void){
    std::string fi_dir = "C:\\Scanning\\Calibration\\FFC\\2025_08_07";
    int width = 1280;
    int height = 1024;
    int npoints = 4;
    int nfiles_per_point = 100;
    int bit_depth = 8;
    bool is_little_endian = true;
    calc_linear_ffc_params(fi_dir, width, height, npoints, nfiles_per_point, bit_depth, is_little_endian);

    return 0;
}