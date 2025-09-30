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
#include <unordered_map>
#include <limits> // 数値制限用
#include <filesystem> // パス操作用

#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"




int main(int argc, char* argv[]) {
    std::string defaultConfigFile = "config.txt";

    cxxopts::Options options("ClusterToTrack", "Convert clusters to tracks with configuration");
    

    options.add_options()
        ("i,input", "Input directory", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>())
        ("depth", "Image depth", cxxopts::value<int>()->default_value("572"))
        ("xpitch", "X pitch", cxxopts::value<float>()->default_value("0.27"))
        ("ypitch", "Y pitch", cxxopts::value<float>()->default_value("0.27"))
        ("zpitch", "Z pitch", cxxopts::value<float>()->default_value("0.70"))
        ("xoffset", "X position offset", cxxopts::value<float>()->default_value("0.0"))
        ("yoffset", "Y position offset", cxxopts::value<float>()->default_value("0.0"))
        ("c,config", "Config file", cxxopts::value<std::string>()->default_value(defaultConfigFile))
        ("b,bins", "Number of bins for Surface detection", cxxopts::value<int>()->default_value("3200"))
        ("surface-threshold", "Threshold of surface detection", cxxopts::value<int>()->default_value("3"))
        ("save-config", "Save configuration to file")
        ("top-radius", "Top layer: cylinder radius", cxxopts::value<float>()->default_value("2.0"))
        ("top-height", "Top layer: cylinder height", cxxopts::value<float>()->default_value("100.0"))
        ("top-min-inliers", "Top layer: minimum inliers", cxxopts::value<int>()->default_value("10"))
        ("top-voxel-size", "Top layer: voxel size", cxxopts::value<float>()->default_value("400.0"))
        ("bottom-radius", "Bottom layer: cylinder radius", cxxopts::value<float>()->default_value("2.0"))
        ("bottom-height", "Bottom layer: cylinder height", cxxopts::value<float>()->default_value("100.0"))
        ("bottom-min-inliers", "Bottom layer: minimum inliers", cxxopts::value<int>()->default_value("10"))
        ("bottom-voxel-size", "Bottom layer: voxel size", cxxopts::value<float>()->default_value("400.0"))
        ("merge-distance", "Track merge: distance threshold", cxxopts::value<float>()->default_value("3.0"))
        ("merge-angle", "Track merge: angle threshold", cxxopts::value<float>()->default_value("0.02"))
        ("line-algorithm", "Line detection algorithm definition", cxxopts::value<std::string>()->default_value("cylinder"))
        ("merge-algorithm", "MicroTrack merging algorithm definition", cxxopts::value<std::string>()->default_value("nonmerge"))
        ("fit-algorithm", "MicroTrack fit algorithm definition", cxxopts::value<std::string>()->default_value("Linear"))
        ("h,help", "Show help");

    
    
    auto result = options.parse(argc, argv);
    

    if (result.count("help")) {
        std::cout << options.help() << std::endl;
        return 0;
    }
    

    std::string configFile = result["config"].as<std::string>();
    std::unordered_map<std::string, std::string> config = loadConfig(configFile);

    // =========================================================================
    // パラメータ定義とコマンドライン/設定ファイルからの読み込み (優先順位: コマンドライン > 設定ファイル > デフォルト)
    // =========================================================================
    

    // 文字列パラメータ
    std::string inputDir = getParameter<std::string>(result, config, "input", "");
    std::string outputDir = getParameter<std::string>(result, config, "output", "");
    

    // 数値パラメータ
    int depth = getParameter<int>(result, config, "depth", 572);
    float xpitch = getParameter<float>(result, config, "xpitch", 0.27f);
    float ypitch = getParameter<float>(result, config, "ypitch", 0.27f);
    float zpitch = getParameter<float>(result, config, "zpitch", 0.70f);

    float xoffset = getParameter<float>(result, config, "xoffset", 0.0);
    float yoffset = getParameter<float>(result, config, "yoffset", 0.0);


    float top_radius = getParameter<float>(result, config, "top-radius", 2.0f);
    float top_height = getParameter<float>(result, config, "top-height", 100.0f);
    int top_minInliers = getParameter<int>(result, config, "top-min-inliers", 10);
    float top_voxelSize = getParameter<float>(result, config, "top-voxel-size", 400.0f);

    float bottom_radius = getParameter<float>(result, config, "bottom-radius", 2.0f);
    float bottom_height = getParameter<float>(result, config, "bottom-height", 100.0f);
    int bottom_minInliers = getParameter<int>(result, config, "bottom-min-inliers", 10);
    float bottom_voxelSize = getParameter<float>(result, config, "bottom-voxel-size", 400.0f);

    float mergeDistThreshold = getParameter<float>(result, config, "merge-distance", 3.0f);
    float mergeAngleThreshold = getParameter<float>(result, config, "merge-angle", 0.02f);

    int bins = getParameter<int>(result, config, "bins", 3200);
    int surface_threshold = getParameter<int>(result, config, "surface-threshold", 3);

    std::string line_algorithm = getParameter<std::string>(result, config, "line-algorithm", "cylinder");
    std::string merge_algorithm = getParameter<std::string>(result, config, "merge-algorithm", "nonmerge");
    std::string fit_algorithm = getParameter<std::string>(result, config, "fit-algorithm", "Linear");
    


    // =========================================================================
    // パラメータの範囲チェック
    // =========================================================================

    if (top_radius < 0.0f || top_radius > std::numeric_limits<float>::max()) {
        std::cerr << "[ERROR] Invalid top radius value." << std::endl;
        return 1;
    }

    if (bottom_radius < 0.0f || bottom_radius > std::numeric_limits<float>::max()) {
        std::cerr << "[ERROR] Invalid bottom radius value." << std::endl;
        return 1;
    }

    // =========================================================================
    // 出力ディレクトリの作成
    // =========================================================================

    if (!makeDirectory(outputDir)) {
        std::cerr << "[ERROR] Failed to create output directory." << std::endl;
        return 1;
    }

    // =========================================================================
    // 設定の保存
    // =========================================================================

    if (result.count("save-config")) {
        std::unordered_map<std::string, std::string> toSave = {
            {"input", inputDir},
            {"output", outputDir},
            {"depth", std::to_string(depth)},
            {"xpitch", std::to_string(xpitch)},
            {"ypitch", std::to_string(ypitch)},
            {"zpitch", std::to_string(zpitch)},
            {"top-radius", std::to_string(top_radius)},
            {"top-height", std::to_string(top_height)},
            {"top-min-inliers", std::to_string(top_minInliers)},
            {"top-voxel-size", std::to_string(top_voxelSize)},
            {"bottom-radius", std::to_string(bottom_radius)},
            {"bottom-height", std::to_string(bottom_height)},
            {"bottom-min-inliers", std::to_string(bottom_minInliers)},
            {"bottom-voxel-size", std::to_string(bottom_voxelSize)},
            {"merge-distance", std::to_string(mergeDistThreshold)},
            {"merge-angle", std::to_string(mergeAngleThreshold)},
            {"bins", std::to_string(bins)},
            {"surface-threshold", std::to_string(surface_threshold)}
        };
        saveConfig(configFile, toSave);
        std::cout << "[INFO] Configuration saved to " << configFile << std::endl;
    }

    // =========================================================================
    // パラメータの表示
    // =========================================================================

    std::cout << "[INFO] Input Dir  : " << inputDir << std::endl;
    std::cout << "[INFO] Output Dir : " << outputDir << std::endl;
    std::cout << "[INFO] Depth      : " << depth << std::endl;
    std::cout << "[INFO] Pitches    : " << xpitch << ", " << ypitch << ", " << zpitch << std::endl;

    // =========================================================================
    // 以降の処理 (パラメータを使用)
    // =========================================================================


    //クラスターのロード
    std::cout << "Loading clusters..." << std::endl;
    std::filesystem::path topClustersPath = std::filesystem::path(inputDir) / "top_clusters.clst";
    std::filesystem::path bottomClustersPath = std::filesystem::path(inputDir) / "bottom_clusters.clst";

    std::vector<Cluster> topclusters = LoadClusters(topClustersPath.string());
    std::vector<Cluster> bottomclusters = LoadClusters(bottomClustersPath.string());


    //座標系の統一
    std::cout << "Translating clusters..." << std::endl;
    int offset = depth / 2.0;
    int xoffsetpix = static_cast<int>(xoffset / xpitch);
    int yoffsetpix = static_cast<int>(yoffset / ypitch);
    for (auto& cluster : bottomclusters) {
        cluster.translate(xoffsetpix, yoffsetpix, offset);
    }
    for(auto& cluster: topclusters){
        cluster.translate(xoffsetpix, yoffsetpix, 0);
    }


    //表面検出
    std::cout << "Detecting surfaces..." << std::endl;
    std::filesystem::path topSurfacePngPath = std::filesystem::path(outputDir) / "top_surface.png";
    std::filesystem::path topSurfaceRootPath = std::filesystem::path(outputDir) / "top_surface.root";
    std::filesystem::path bottomSurfacePngPath = std::filesystem::path(outputDir) / "bottom_surface.png";
    std::filesystem::path bottomSurfaceRootPath = std::filesystem::path(outputDir) / "bottom_surface.root";

    auto topsurfaces = SurfaceDetection(topclusters, depth, zpitch, bins, surface_threshold,
        topSurfacePngPath.string(), topSurfaceRootPath.string(), SurfaceDetection_ClusterDistribution);
    auto bottomSurfaces = SurfaceDetection(bottomclusters, depth, zpitch, bins, surface_threshold,
        bottomSurfacePngPath.string(), bottomSurfaceRootPath.string(), SurfaceDetection_ClusterDistribution);

    std::cout << "Top surfaces: " << topsurfaces.first << ", " << topsurfaces.second << std::endl;
    std::cout << "Bottom surfaces: " << bottomSurfaces.first << ", " << bottomSurfaces.second << std::endl;


    //クラスターを点群にコンバート
    std::cout << "Converting clusters to point clouds..." << std::endl;
    ClusterToPointCloud converter(xpitch, ypitch, zpitch, 2, 2, 5);
    PointCloud topPointCloud = converter.convertToPointCloudByZSliceCentroid(topclusters);
    PointCloud bottomPointCloud = converter.convertToPointCloudByZSliceCentroid(bottomclusters);

    PointCloud topPointCloud_3D = converter.convertToPointCloudByCentroid(topclusters);
    PointCloud bottomPointCloud_3D = converter.convertToPointCloudByCentroid(bottomclusters);

    
    std::cout << "Top point cloud size: " << topPointCloud.getSize() << std::endl;
    std::cout << "Top candidate point cloud size: " << topPointCloud_3D.getSize() << std::endl;
    
    std::cout << "Bottom point cloud size: " << bottomPointCloud.getSize() << std::endl;
    std::cout << "Bottom candidate point cloud size: " << bottomPointCloud_3D.getSize() << std::endl;
    


    //マイクロトラック検出
    std::cout << "Detecting MicroTracks..." << std::endl;
    LineCandidateCut cutfunc = [](const point& p1, const point& p2) {
        float dist = calcDistance(p1, p2);
        if (dist > 100.0f || dist < 3.0f) return false;
        float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
        if (dz == 0) return false;
        float tanX = dx / dz, tanY = dy / dz;
        return sqrt(tanX * tanX + tanY * tanY) < 0.2f;
    };

    
    //マイクロトラックビルダーの作成

    MicroTrackBuilder topBuilder(top_radius, top_height, top_minInliers, top_voxelSize, TopLayer, cutfunc);
    // std::vector<MicroTrack> topTracks = topBuilder.build(topPointCloud, line_algorithm, fit_algorithm);
    std::vector<MicroTrack> topTracks = topBuilder.build_candidateLinedetection(topPointCloud, topPointCloud_3D);
    float topCenterZ = (topsurfaces.first + topsurfaces.second) / 2.0f;

    MicroTrackBuilder bottomBuilder(bottom_radius, bottom_height, bottom_minInliers, bottom_voxelSize, BottomLayer, cutfunc);
    // std::vector<MicroTrack> bottomTracks = bottomBuilder.build(bottomPointCloud, line_algorithm, fit_algorithm);
    std::vector<MicroTrack> bottomTracks = bottomBuilder.build_candidateLinedetection(bottomPointCloud, bottomPointCloud_3D);
    float bottomCenterZ = (bottomSurfaces.first + bottomSurfaces.second) / 2.0f;


    //検出したマイクロトラックを合成
    merge(merge_algorithm, topTracks, topCenterZ, mergeDistThreshold, mergeAngleThreshold);

    merge(merge_algorithm, bottomTracks, bottomCenterZ, mergeDistThreshold, mergeAngleThreshold);

    std::cout << "Top tracks size: " << topTracks.size() << std::endl;
    std::cout << "Bottom tracks size: " << bottomTracks.size() << std::endl;

    //トラックごとに輝度値の極大値となるような点のみを保持していく
    for(auto& mt : topTracks){
        std::vector<point>filteredPoints;
        for(int i = 1; i< mt.points.size()-1;i++){
            point prev = mt.points[i-1];
            point curr = mt.points[i];
            point next = mt.points[i+1];
            if(curr.value > prev.value && curr.value > next.value){
                filteredPoints.push_back(curr);
            }
        }
        mt.points = filteredPoints;
    }

    for(auto& mt : bottomTracks){
        std::vector<point>filteredPoints;
        for(int i = 1; i< mt.points.size()-1;i++){
            point prev = mt.points[i-1];
            point curr = mt.points[i];
            point next = mt.points[i+1];
            if(curr.value > prev.value && curr.value > next.value){
                filteredPoints.push_back(curr);
            }
        }
        mt.points = filteredPoints;
    }
    
    //マイクロトラックのリフィット
    std::cout << "Refitting MicroTracks..." << std::endl;
    // float factor = 0.01f; // 重みの係数
    // Refit_weighted(topTracks, factor, topsurfaces.second);
    // Refit_weighted(bottomTracks, factor, bottomSurfaces.first);
    JustRefit(topTracks);
    JustRefit(bottomTracks);

    //マイクロトラックの保存
    std::filesystem::path topTrackFilename = std::filesystem::path(outputDir) / "topMT.root";
    std::filesystem::path bottomTrackFilename = std::filesystem::path(outputDir) / "bottomMT.root";

    saveMicroTracks(topTracks, topTrackFilename.string());
    saveMicroTracks(bottomTracks, bottomTrackFilename.string());


    //コンフィグファイルの保存
    std::filesystem::path configOutputPath = std::filesystem::path(outputDir) / "config.txt";
    std::unordered_map<std::string, std::string> configOut = {
        {"input", inputDir},
        {"output", outputDir},
        {"depth", std::to_string(depth)},
        {"xpitch", std::to_string(xpitch)},
        {"ypitch", std::to_string(ypitch)},
        {"zpitch", std::to_string(zpitch)},
        {"top-radius", std::to_string(top_radius)},
        {"top-height", std::to_string(top_height)},
        {"top-min-inliers", std::to_string(top_minInliers)},
        {"top-voxel-size", std::to_string(top_voxelSize)},
        {"bottom-radius", std::to_string(bottom_radius)},
        {"bottom-height", std::to_string(bottom_height)},
        {"bottom-min-inliers", std::to_string(bottom_minInliers)},
        {"bottom-voxel-size", std::to_string(bottom_voxelSize)},
        {"merge-distance", std::to_string(mergeDistThreshold)},
        {"merge-angle", std::to_string(mergeAngleThreshold)},
        {"bins", std::to_string(bins)},
        {"surface-threshold", std::to_string(surface_threshold)}
    };
    saveConfig(configOutputPath.string(), configOut);


    //表面情報の保存
    std::filesystem::path surfaceFileOutputPath = std::filesystem::path(outputDir) / "surfaces.txt";
    std::ofstream surfaceFile(surfaceFileOutputPath.string());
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