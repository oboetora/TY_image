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

    // ImageND input(width, height, depth);
    // loadImageAuto(inputFilename, input, 8, true);

    // ImageND topImage = crop(input, 0, 0, 0, width, height, depth/2);
    // ImageND bottomImage = crop(input, 0, 0, depth/2, width, height, depth/2);


    // std::vector< Cluster> topclusters = Clustering(topImage, threshold, CLST_DFS);
    // std::vector< Cluster> bottomclusters = Clustering(bottomImage, threshold, CLST_DFS);
    // std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

    // SaveClusters(topclusters, outputDir + "top_clusters.clst");
    // SaveClusters(bottomclusters, outputDir + "bottom_clusters.clst");

    //クラスターを読み込み
    std::cout << "Loading clusters..." << std::endl;
    std::vector< Cluster> topclusters = LoadClusters(outputDir + "top_clusters.clst");
    std::vector< Cluster> bottomclusters = LoadClusters(outputDir + "bottom_clusters.clst");
    std::cout << " " << std::endl;

    //クラスターの座標を変換。トップレイヤーはそのまま、ボトムレイヤーは深度の半分だけ下に移動
    std::cout << "Translating clusters..." << std::endl;
    int offset = depth / 2.0f;
    for (auto& cluster : bottomclusters) {
        cluster.translate(0, 0, offset);
    }
    std::cout << " " << std::endl;

    // 表面検出
    std::cout << "Detecting surfaces..." << std::endl;
    std::pair<float, float> topsurfaces = SurfaceDetection(topclusters, depth, zpitch, 3200, 5, outputDir + "top_surface.png", outputDir + "top_surface.root", SurfaceDetection_ClusterDistribution);
    std::pair<float, float> bottomSurfaces = SurfaceDetection(bottomclusters, depth, zpitch, 3200, 5, outputDir + "bottom_surface.png", outputDir + "bottom_surface.root", SurfaceDetection_ClusterDistribution);
    
    std::cout << "Top surfaces: " << topsurfaces.first << ", " << topsurfaces.second << std::endl;
    std::cout << "Bottom surfaces: " << bottomSurfaces.first << ", " << bottomSurfaces.second << std::endl;
    float toplayerthickness = topsurfaces.second - topsurfaces.first;
    float bottomlayerthickness = bottomSurfaces.second - bottomSurfaces.first;
    std::cout << "Top layer thickness: " << toplayerthickness << " um" << std::endl;
    std::cout << "Bottom layer thickness: " << bottomlayerthickness << " um" << std::endl;


    // クラスタをポイントクラウドに変換
    std::cout << "Converting clusters to point clouds..." << std::endl;
    ClusterToPointCloud converter(xpitch, ypitch, zpitch, 3, 3, 5);
    PointCloud topPointCloud = converter.convertToPointCloudByZSliceCentroid(topclusters);
    PointCloud bottomPointCloud = converter.convertToPointCloudByZSliceCentroid(bottomclusters);

    std::cout << "Top point cloud size: " << topPointCloud.getSize() << std::endl;
    std::cout << "Bottom point cloud size: " << bottomPointCloud.getSize() << std::endl;

    //直線検出
    std::cout << "Detecting MicroTracks..." << std::endl;

    // LineCandidateCut cutfunc = [](const point& p1, const point& p2) {
    //     float dist = calcDistance(p1, p2);
    //     if (dist > 25.0f) return false;
    //     if (dist < 1.0f) return false;
    //     float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
    //     if (dz == 0) return false;
    //     float tanX = dx / dz, tanY = dy / dz;
    //     if ((tanX * tanX + tanY * tanY) > 0.2f) return false;
    //     return true;
    // };

    // MicroTrackBuilder topBuilder(1.0f, 1.0f, 5, 100.0f, TopLayer, cutfunc);
    // std::vector<MicroTrack> topTracks = topBuilder.build(topPointCloud);

    // MicroTrackBuilder bottomBuilder(1.0f, 1.0f, 5, 100.0f, BottomLayer, cutfunc);
    // std::vector<MicroTrack> bottomTracks = bottomBuilder.build(bottomPointCloud);

    // std::cout << "Top tracks size: " << topTracks.size() << std::endl;
    // std::cout << "Bottom tracks size: " << bottomTracks.size() << std::endl;

    // // マイクロトラックを保存
    std::string topTrackFilename = outputDir + "topMT.root";
    std::string bottomTrackFilename = outputDir + "bottomMT.root";
    // saveMicroTracks(topTracks, topTrackFilename);
    // saveMicroTracks(bottomTracks, bottomTrackFilename);

    std::vector<MicroTrack> loadedTopTracks = loadMicroTracks(topTrackFilename);
    std::vector<MicroTrack> loadedBottomTracks = loadMicroTracks(bottomTrackFilename);
    std::cout << "Loaded top tracks size: " << loadedTopTracks.size() << std::endl;
    std::cout << "Loaded bottom tracks size: " << loadedBottomTracks.size() << std::endl;

    //ベーストラックを構築
    std::vector<BaseTrack> baseTracks;

    float topBorder = topsurfaces.second;
    float bottomBorder = bottomSurfaces.first;

    YoshimotoParams params;
    BaseTrackBuilder builder(5, params, 0.0f);
    baseTracks = builder.build(loadedTopTracks, loadedBottomTracks, topBorder, bottomBorder);
    std::cout << "Base tracks size: " << baseTracks.size() << std::endl;

    // ベーストラックを保存
    std::string baseTrackFilename = outputDir + "baseTracks.root";
    saveBaseTracksToNtuple(baseTracks, baseTrackFilename);
    std::cout << "Base tracks saved to: " << baseTrackFilename << std::endl;

}