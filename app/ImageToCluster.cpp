#include "cxxopts.hpp"
#include "utility.h"
#include "ConfigIO.h"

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



int main(int argc, char* argv[]) {
    cxxopts::Options options("ClusterExtractor", "3D image clustering and extraction tool");

    options.add_options()
        ("i,input", "Input directory", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>())
        ("width", "Image width", cxxopts::value<int>()->default_value("640"))
        ("height", "Image height", cxxopts::value<int>()->default_value("512"))
        ("depth", "Image depth", cxxopts::value<int>()->default_value("572"))
        ("xpitch", "X pitch (um)", cxxopts::value<float>()->default_value("0.27"))
        ("ypitch", "Y pitch (um)", cxxopts::value<float>()->default_value("0.27"))
        ("zpitch", "Z pitch (um)", cxxopts::value<float>()->default_value("0.72"))
        ("h,help", "Print help");

    auto result = options.parse(argc, argv);

    if (result.count("help") || !result.count("input") || !result.count("output")) {
        std::cout << options.help() << std::endl;
        return 0;
    }

    // 引数取得
    std::string inputDir = result["input"].as<std::string>();
    std::string outputDir = result["output"].as<std::string>();
    int width = result["width"].as<int>();
    int height = result["height"].as<int>();
    int depth = result["depth"].as<int>();
    float xpitch = result["xpitch"].as<float>();
    float ypitch = result["ypitch"].as<float>();
    float zpitch = result["zpitch"].as<float>();

    if (!makeDirectory(outputDir)) {
        std::cerr << "[ERROR] Cannot proceed without output directory." << std::endl;
        return 1;
    }

    // 残りの処理
    std::string inputFilename = inputDir + "/Basic_Preparation_ZSC/BGDIFF/";

    float threshold = 7.0f / 255.0f;

    ImageND input(width, height, depth);
    loadImageAuto(inputFilename, input, 8, true);

    ImageND topImage = crop(input, 0, 0, 0, width, height, depth / 2);
    ImageND bottomImage = crop(input, 0, 0, depth / 2, width, height, depth / 2);

    std::vector<Cluster> topclusters = Clustering(topImage, threshold, CLST_DFS);
    std::vector<Cluster> bottomclusters = Clustering(bottomImage, threshold, CLST_DFS);

    std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

    SaveClusters(topclusters, outputDir + "/top_clusters.clst");
    SaveClusters(bottomclusters, outputDir + "/bottom_clusters.clst");

    std::unordered_map<std::string, std::string> configOut = {
        {"input", inputDir},
        {"output", outputDir},
        {"width", std::to_string(width)},
        {"height", std::to_string(height)},
        {"depth", std::to_string(depth)},
        {"xpitch", std::to_string(xpitch)},
        {"ypitch", std::to_string(ypitch)},
        {"zpitch", std::to_string(zpitch)}
    };

    saveConfig(outputDir + "/config.txt", configOut);

    return 0;
}
