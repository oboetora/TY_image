#include "Image/ImageND.h"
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

#include <iostream>
#include <vector>
#include <fstream>
#include <string>


std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\" + std::to_string(0) + "\\";
std::string outputDir = inputDir + "\\NewLib\\";
std::string inputFilename = inputDir + "\\Basic_Preparation_ZSC\\BGDIFF\\";

int main(void){
    int width = 640;
    int height = 512;
    int depth = 572;
    float threshold = 7.0f / 255.0f;
    
    float xpitch = 0.27f;
    float ypitch = 0.27f;
    float zpitch = 0.72f;

    ImageND input(width, height, depth);
    loadImageAuto(inputFilename, input, 8, true);

    ImageND topImage = crop(input, 0, 0, 0, width, height, depth/2);
    ImageND bottomImage = crop(input, 0, 0, depth/2, width, height, depth/2);


    std::vector< Cluster> topclusters = Clustering(topImage, threshold, CLST_DFS);
    std::vector< Cluster> bottomclusters = Clustering(bottomImage, threshold, CLST_DFS);
    std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

    SaveClusters(topclusters, outputDir + "top_clusters.clst");
    SaveClusters(bottomclusters, outputDir + "bottom_clusters.clst");

}
