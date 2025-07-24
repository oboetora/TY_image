#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Track/MicroTrack.h"
#include "PointCloud/PointCloud.h"
#include <random>
#include <cstdio>
#include <iostream>
#include <TROOT.h>
#include <vector>

struct RootDictLoader {
    RootDictLoader() {
        gROOT->ProcessLine("#include <vector>");
    }
};
RootDictLoader _rootDictLoader;

// TEST_CASE("MicroTrackBuilder: Single Line", "[microtrack]") {
//     // 直線上に並んだ点群を作成
//     PointCloud cloud;
//     for (int i = 0; i < 10; ++i) {
//         cloud.addPoint({i, (float)i, (float)i, (float)i, 0.0f});
//     }

//     // MicroTrackBuilderのパラメータ
//     float cylinderRadius = 2.0f;
//     float cylinderHeight = 2.0f;
//     int minInliers = 5;
//     float voxelSize = 3.0f;

//     // カット条件
//     auto cut = [](const point& p1, const point& p2) {
//         float dist = calcDistance(p1, p2);
//         if (dist > 25.0f) return false;
//         if (dist < 1.0f) return false;
//         float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
//         if (dz == 0) return false;
//         float tanX = dx / dz, tanY = dy / dz;
//         return true;
//     };

//     MicroTrackBuilder builder(cylinderRadius, cylinderHeight, minInliers, voxelSize, TopLayer, cut);
//     std::vector<MicroTrack> tracks = builder.build(cloud);

//     REQUIRE(tracks.size() == 1);
//     REQUIRE(tracks[0].getLayerID() == TopLayer);
//     REQUIRE(tracks[0].getPoint1().z <= tracks[0].getPoint2().z);

//     // 保存テスト
//     std::string filename = "test_microtrack.root";
//     saveMicroTracks(tracks, filename);

//     // ロードテスト
//     std::vector<MicroTrack> loaded = loadMicroTracks(filename);
//     REQUIRE(loaded.size() == 1);
//     REQUIRE(loaded[0].getLayerID() == TopLayer);
//     REQUIRE(loaded[0].points.size() == 10);
//     for (size_t i = 0; i < loaded[0].points.size(); ++i) {
//         REQUIRE(loaded[0].points[i].x == Approx(i));
//         REQUIRE(loaded[0].points[i].y == Approx(i));
//         REQUIRE(loaded[0].points[i].z == Approx(i));
//     }
// }

TEST_CASE("MicroTrackBuilder: Multiple Lines with Noise", "[microtrack][complex]") {
    PointCloud cloud;
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist(-10.0f, 10.0f);

    // 5本の直線を生成
    std::vector<std::tuple<float, float, float>> directions = {
        {1.0f, 0.0f, 1.0f},
        {0.0f, 1.0f, 1.0f},
        {1.0f, 1.0f, 1.0f},
        {-1.0f, 1.0f, 1.0f},
        {1.0f, -1.0f, 1.0f}
    };
    int points_per_line = 10;
    int id = 1;
    for (size_t l = 0; l < directions.size(); ++l) {
        float x0 = dist(rng), y0 = dist(rng), z0 = dist(rng); // 各直線の始点をランダムに
        float dx = std::get<0>(directions[l]);
        float dy = std::get<1>(directions[l]);
        float dz = std::get<2>(directions[l]);
        for (int i = 0; i < points_per_line; ++i) {
            float t = i * 1.5f;
            cloud.addPoint({id++, x0 + dx * t, y0 + dy * t, z0 + dz * t, 0.0f});
        }
    }

    // ノイズ点を追加
    int noise_points = 40;
    for (int i = 0; i < noise_points; ++i) {
        cloud.addPoint({id++, dist(rng), dist(rng), dist(rng), 0.0f});
    }

    // パラメータ
    float cylinderRadius = 1.2f;
    float cylinderHeight = 100.0f;
    int minInliers = 3;
    float voxelSize = 100.0f;

    // カット条件
    auto cut = [](const point& p1, const point& p2) {
        float dist = calcDistance(p1, p2);
        if (dist > 25.0f) return false;
        if (dist < 1.0f) return false;
        float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
        if (dz == 0) return false;
        float tanX = dx / dz, tanY = dy / dz;
        if ((tanX * tanX + tanY * tanY) > 4.0f) return false;
        return true;
    };

    MicroTrackBuilder builder(cylinderRadius, cylinderHeight, minInliers, voxelSize, TopLayer, cut);
    std::vector<MicroTrack> tracks = builder.build(cloud);

    REQUIRE(tracks.size() >= 5);
    for (const auto& track : tracks) {
        REQUIRE(track.getLayerID() == TopLayer);
    }

    REQUIRE(tracks[0].points.size() >= 2);
    std::cout << "Number of points: " << tracks[0].points.size() << std::endl;
    // 保存テスト
    std::string filename = "test_microtrack_multi.root";
    saveMicroTracks(tracks, filename);

}

// 読み出しテスト
TEST_CASE("MicroTrackBuilder: Multiple Lines with Noise - Read", "[microtrack][read]") {
    std::string filename = "test_microtrack_multi.root";
    std::vector<MicroTrack> loaded = loadMicroTracks(filename);
    
    // 読み出し内容の検証（例: 1本目のtrackが10点であることを確認）
    REQUIRE(!loaded.empty());
    REQUIRE(loaded[0].getLayerID() == TopLayer);
    REQUIRE(loaded[0].points.size() == 10);

    for (size_t i = 0; i < loaded[0].points.size(); ++i) {
        // ここは保存時の内容に応じて調整してください
        // REQUIRE(loaded[0].points[i].x == Approx(i));
        // REQUIRE(loaded[0].points[i].y == Approx(i));
        // REQUIRE(loaded[0].points[i].z == Approx(i));
    }
}
