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

#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"

// #define LinearFit
#define FixedFit

int main(int argc, char* argv[]) {
    // 初期設定
    std::unordered_map<std::string, std::string> config;
    std::string defaultConfigFile = "config.txt";

    // cxxopts
    cxxopts::Options options("ClusterToTrack", "Convert clusters to tracks with configuration");

    options.add_options()
        ("i,input", "Input directory", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>())
        ("depth", "Image depth", cxxopts::value<int>())
        ("xpitch", "X pitch", cxxopts::value<float>())
        ("ypitch", "Y pitch", cxxopts::value<float>())
        ("zpitch", "Z pitch", cxxopts::value<float>())
        ("c,config", "Config file", cxxopts::value<std::string>()->default_value(defaultConfigFile))
        ("save-config", "Save configuration to file")
        ("h,help", "Show help");

    auto result = options.parse(argc, argv);

    if (result.count("help")) {
        std::cout << options.help() << std::endl;
        return 0;
    }

    // 設定ファイルの読み込み
    std::string configFile = result["config"].as<std::string>();
    config = loadConfig(configFile);

    auto getOr = [&](const std::string& key, const std::string& def) -> std::string {
        return config.count(key) ? config[key] : def;
    };

    // 初期化
    std::string inputDir = getOr("input", "");
    std::string outputDir = getOr("output", inputDir + "/NewLib");
    int depth = std::stoi(getOr("depth", "572"));
    float xpitch = std::stof(getOr("xpitch", "0.27"));
    float ypitch = std::stof(getOr("ypitch", "0.27"));
    float zpitch = std::stof(getOr("zpitch", "0.72"));

    // コマンドライン引数で上書き
    if (result.count("input")) inputDir = result["input"].as<std::string>();
    if (result.count("output")) outputDir = result["output"].as<std::string>();
    if (result.count("depth")) depth = result["depth"].as<int>();
    if (result.count("xpitch")) xpitch = result["xpitch"].as<float>();
    if (result.count("ypitch")) ypitch = result["ypitch"].as<float>();
    if (result.count("zpitch")) zpitch = result["zpitch"].as<float>();

    if (!makeDirectory(outputDir)) {
        std::cerr << "[ERROR] Failed to create output directory." << std::endl;
        return 1;
    }

    if (result.count("save-config")) {
        std::unordered_map<std::string, std::string> toSave = {
            {"input", inputDir},
            {"output", outputDir},
            {"depth", std::to_string(depth)},
            {"xpitch", std::to_string(xpitch)},
            {"ypitch", std::to_string(ypitch)},
            {"zpitch", std::to_string(zpitch)}
        };
        saveConfig(configFile, toSave);
        std::cout << "[INFO] Configuration saved to " << configFile << std::endl;
    }

    std::cout << "[INFO] Input Dir  : " << inputDir << std::endl;
    std::cout << "[INFO] Output Dir : " << outputDir << std::endl;
    std::cout << "[INFO] Depth      : " << depth << std::endl;
    std::cout << "[INFO] Pitches    : " << xpitch << ", " << ypitch << ", " << zpitch << std::endl;

    // === 以下元の処理 ===


    std::cout << "Loading clusters..." << std::endl;
    std::vector<Cluster> topclusters = LoadClusters(inputDir + "\\top_clusters.clst");
    std::vector<Cluster> bottomclusters = LoadClusters(inputDir + "\\bottom_clusters.clst");
    std::cout << std::endl;

    std::cout << "Translating clusters..." << std::endl;
    int offset = depth / 2.0;
    for (auto& cluster : bottomclusters) {
        cluster.translate(0, 0, offset);
    }

    std::cout << "Detecting surfaces..." << std::endl;
    std::pair<float, float> topsurfaces = SurfaceDetection(topclusters, depth, zpitch, 3200, 3,
        outputDir + "\\top_surface.png", outputDir + "\\top_surface.root", SurfaceDetection_ClusterDistribution);
    std::pair<float, float> bottomSurfaces = SurfaceDetection(bottomclusters, depth, zpitch, 3200, 3,
        outputDir + "\\bottom_surface.png", outputDir + "\\bottom_surface.root", SurfaceDetection_ClusterDistribution);

    std::cout << "Top surfaces: " << topsurfaces.first << ", " << topsurfaces.second << std::endl;
    std::cout << "Bottom surfaces: " << bottomSurfaces.first << ", " << bottomSurfaces.second << std::endl;
    std::cout << "Top layer thickness: " << (topsurfaces.second - topsurfaces.first) << " um" << std::endl;
    std::cout << "Bottom layer thickness: " << (bottomSurfaces.second - bottomSurfaces.first) << " um" << std::endl;

    std::cout << "Converting clusters to point clouds..." << std::endl;
    ClusterToPointCloud converter(xpitch, ypitch, zpitch, 2, 2, 20);//default: 2,2,30
    PointCloud topPointCloud = converter.convertToPointCloudByZSliceCentroid(topclusters);
    PointCloud bottomPointCloud = converter.convertToPointCloudByZSliceCentroid(bottomclusters);

    std::cout << "Top point cloud size: " << topPointCloud.getSize() << std::endl;
    std::cout << "Bottom point cloud size: " << bottomPointCloud.getSize() << std::endl;

    std::cout << "Detecting MicroTracks..." << std::endl;

    LineCandidateCut cutfunc = [](const point& p1, const point& p2) {
        float dist = calcDistance(p1, p2);
        if (dist > 25.0f || dist < 3.0f) return false;
        float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
        if (dz == 0) return false;
        float tanX = dx / dz, tanY = dy / dz;
        return sqrt(tanX * tanX + tanY * tanY) < 0.2f;
    };

    MicroTrackBuilder topBuilder(2.0f, 100.0f, 10, 400.0f, TopLayer, cutfunc);//default: 2.0f, 100.0f, 10, 400.0f
    std::vector<MicroTrack> topTracks = topBuilder.build(topPointCloud);
    float topCenterZ = (topsurfaces.first + topsurfaces.second) / 2.0f;
    // mergeTracksRecursive(topTracks, topCenterZ, 3.0f, 0.02f);//default: 3.0f, 0.02f;
    mergeTracks2DDistanceIterative(topTracks, 3.0f); // 2D距離でのマージ

    #ifdef FixedFit
    Refit(topTracks, topsurfaces.second);
    #endif


    MicroTrackBuilder bottomBuilder(2.0f, 100.0f, 10, 400.0f, BottomLayer, cutfunc);
    std::vector<MicroTrack> bottomTracks = bottomBuilder.build(bottomPointCloud);
    float bottomCenterZ = (bottomSurfaces.first + bottomSurfaces.second) / 2.0f;
    // mergeTracksRecursive(bottomTracks, bottomCenterZ, 3.0f, 0.02f);
    mergeTracks2DDistanceIterative(bottomTracks, 3.0f); // 2D距離でのマージ


    #ifdef FixedFit
    Refit(bottomTracks, bottomSurfaces.first);
    #endif

    std::cout << "Top tracks size: " << topTracks.size() << std::endl;
    std::cout << "Bottom tracks size: " << bottomTracks.size() << std::endl;

    std::string topTrackFilename = outputDir + "\\topMT.root";
    std::string bottomTrackFilename = outputDir + "\\bottomMT.root";
    saveMicroTracks(topTracks, topTrackFilename);
    saveMicroTracks(bottomTracks, bottomTrackFilename);

    // 入力ディレクトリに保存（履歴用）
    std::unordered_map<std::string, std::string> configOut = {
        {"input", inputDir},
        {"output", outputDir},
        {"depth", std::to_string(depth)},
        {"xpitch", std::to_string(xpitch)},
        {"ypitch", std::to_string(ypitch)},
        {"zpitch", std::to_string(zpitch)}
    };
    saveConfig(inputDir + "/config.txt", configOut);

    // Surface情報を surfaces.txt に保存
    std::ofstream surfaceFile(outputDir + "\\surfaces.txt");
    if (surfaceFile.is_open()) {
        surfaceFile << "# Surface detection results (unit: um)\n";
        surfaceFile << "TopSurfaceMin: " << topsurfaces.first << "\n";
        surfaceFile << "TopSurfaceMax: " << topsurfaces.second << "\n";
        surfaceFile << "BottomSurfaceMin: " << bottomSurfaces.first << "\n";
        surfaceFile << "BottomSurfaceMax: " << bottomSurfaces.second << "\n";
        surfaceFile << "TopLayerThickness: " << (topsurfaces.second - topsurfaces.first) << "\n";
        surfaceFile << "BottomLayerThickness: " << (bottomSurfaces.second - bottomSurfaces.first) << "\n";
        surfaceFile.close();
        std::cout << "[INFO] Surface data saved to surfaces.txt" << std::endl;
    } else {
        std::cerr << "[ERROR] Could not write surfaces.txt" << std::endl;
    }

    return 0;
}
