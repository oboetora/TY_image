#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "LineDetection/LineDetection.h"
#include "Track/Track.h"
#include "PointCloud/PointCloud.h"

TEST_CASE("LineDetection: Detect Lines", "[linedetection]") {
    // 点群を作成
    PointCloud cloud;
    cloud.addPoint({1, 1.0f, 1.0f, 1.0f, 0.0f});
    cloud.addPoint({2, 2.0f, 1.0f, 1.0f, 0.0f});
    cloud.addPoint({3, 1.0f, 3.0f, 3.0f, 0.0f});
    cloud.addPoint({4, 4.0f, 4.0f, 1.0f, 0.0f});
    cloud.addPoint({5, 5.0f, 5.0f, 1.0f, 0.0f});

    // パラメータを設定
    float cylinderRadius = 0.5f;
    float cylinderHeight = 2.0f;
    int minInliers = 5;
    float voxelSize = 1.0f;

    // 直線を検出
    std::vector<std::vector<point>> lines = LineDetection(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize);

    // 直線を検出
    auto cut = [](const point& p1, const point& p2) {
        float dist = calcDistance(p1, p2);
        if (dist > 25.0f) return false;
        if (dist < 1.0f) return false;
        float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
        if (dz == 0) return false;
        float tanX = dx / dz, tanY = dy / dz;
        if ((tanX * tanX + tanY * tanY) > 0.01f) return false;
        return true;    
    };

    // 結果を検証
    REQUIRE(lines.size() == 0);
    // 適切にパラメータを調整することでテストをパスするようにしてください
}


TEST_CASE("LineDetection: Detect Lines - Single Line", "[linedetection]") {
    // 点群を作成 (直線上に並んだ点)
    PointCloud cloud;
    for (int i = 0; i < 10; ++i) {
        cloud.addPoint({i, (float)i, (float)i, (float)i, 0.0f});
    }


    // パラメータを設定 (適切に調整)
    float cylinderRadius = 2.0f;
    float cylinderHeight = 2.0f;
    int minInliers = 5;
    float voxelSize = 3.0f;

    // 直線を検出
    auto cut = [](const point& p1, const point& p2) {
        float dist = calcDistance(p1, p2);
        if (dist > 25.0f) return false;
        if (dist < 1.0f) return false;
        float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
        if (dz == 0) return false;
        float tanX = dx / dz, tanY = dy / dz;
        // if ((tanX * tanX + tanY * tanY) > 0.04f) return false;
        return true;    
    };

    std::vector<std::vector<point>> lines = LineDetection(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cut);

    // 結果を検証
    REQUIRE(lines.size() == 1); // 直線が 1 つ検出されるはず
    REQUIRE(lines[0].size() >= minInliers); // インライアの数が最小値以上であるはず

    // (オプション) 検出された直線のパラメータを検証
    // 例：直線の方向ベクトル、位置など
}


TEST_CASE("LineDetection: Multiple Lines with Noise", "[linedetection][complex]") {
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
    int minInliers = 8;
    float voxelSize = 100.0f; // ボクセル化なし

    // カット条件
    auto cut = [](const point& p1, const point& p2) {
        float dist = calcDistance(p1, p2);
        if (dist > 25.0f) return false;
        if (dist < 1.0f) return false;
        float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
        if (dz == 0) return false;
        float tanX = dx / dz, tanY = dy / dz;
        if ((tanX * tanX + tanY * tanY) > 4.0f) return false; // 角度の許容範囲を広めに
        return true;
    };

    std::vector<std::vector<point>> lines = LineDetection(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cut);

    // 5本以上の直線が検出されることを期待
    REQUIRE(lines.size() >= 5);
    for (const auto& line : lines) {
        REQUIRE(line.size() >= minInliers);
    }
}