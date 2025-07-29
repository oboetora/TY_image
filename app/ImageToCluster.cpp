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
    // 初期設定
    std::unordered_map<std::string, std::string> config;
    std::string defaultConfigFile = "config.txt";

    // cxxopts
    cxxopts::Options options("ClusterTool", "Clustering 3D image data with configuration support");

    options.add_options()
        ("i,input", "Input directory", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>())
        ("width", "Image width", cxxopts::value<int>())
        ("height", "Image height", cxxopts::value<int>())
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

    // 辞書から取得（なければデフォルト）
    auto getOr = [&](const std::string& key, const std::string& def) -> std::string {
        return config.count(key) ? config[key] : def;
    };

    // 設定の初期化（設定ファイル or デフォルト）
    std::string inputDir  = getOr("input", "");
    std::string outputDir = getOr("output", inputDir + "NewLib/");
    int width   = std::stoi(getOr("width", "640"));
    int height  = std::stoi(getOr("height", "512"));
    int depth   = std::stoi(getOr("depth", "572"));
    float xpitch = std::stof(getOr("xpitch", "0.27"));
    float ypitch = std::stof(getOr("ypitch", "0.27"));
    float zpitch = std::stof(getOr("zpitch", "0.72"));

    // コマンドライン引数で上書き
    if (result.count("input")) inputDir = result["input"].as<std::string>();
    if (result.count("output")) outputDir = result["output"].as<std::string>();
    if (result.count("width")) width = result["width"].as<int>();
    if (result.count("height")) height = result["height"].as<int>();
    if (result.count("depth")) depth = result["depth"].as<int>();
    if (result.count("xpitch")) xpitch = result["xpitch"].as<float>();
    if (result.count("ypitch")) ypitch = result["ypitch"].as<float>();
    if (result.count("zpitch")) zpitch = result["zpitch"].as<float>();

    // ディレクトリの作成
    if (!makeDirectory(outputDir)) {
        std::cerr << "[ERROR] Output directory creation failed.\n";
        return 1;
    }

    // 設定の保存
    if (result.count("save-config")) {
        std::unordered_map<std::string, std::string> toSave = {
            {"input", inputDir},
            {"output", outputDir},
            {"width", std::to_string(width)},
            {"height", std::to_string(height)},
            {"depth", std::to_string(depth)},
            {"xpitch", std::to_string(xpitch)},
            {"ypitch", std::to_string(ypitch)},
            {"zpitch", std::to_string(zpitch)}
        };
        saveConfig(configFile, toSave);
        std::cout << "[INFO] Configuration saved to " << configFile << std::endl;
    }

    // 確認出力
    std::cout << "[INFO] Input  Dir: " << inputDir << "\n";
    std::cout << "[INFO] Output Dir: " << outputDir << "\n";
    std::cout << "[INFO] Size       : " << width << " x " << height << " x " << depth << "\n";
    std::cout << "[INFO] Pitches    : " << xpitch << ", " << ypitch << ", " << zpitch << "\n";

    // --- 以下、ImageND処理等をここに入れる ---

    // 残りの処理
    // std::string inputDir = "/Basic_Preparation_ZSC/BGDIFF/";

    float threshold = 7.0f / 255.0f;

    ImageND input(width, height, depth);
    loadImageAuto(inputDir, input, 8, true);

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

    saveConfig(inputDir + "/config.txt", configOut);

    return 0;
}
