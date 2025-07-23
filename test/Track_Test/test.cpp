#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Track/Track.h" // Track クラスのヘッダー
#include "Track/Tracking.h" // フィット関数のヘッダー
#include <vector>
#include <random>

TEST_CASE("Track: Get Point on Track by Z", "[track]") {
    // Track オブジェクトを作成
    Track track;
    point p1 = { 1, 1.0f, 1.0f, 1.0f, 0.0f };
    point p2 = { 2, 10.0f, 10.0f, 5.0f, 0.0f };
    track.createTrackFromPoints(p1, p2);

    // Z 座標を指定して、直線上の点を取得
    float z = 3.0f;
    point p = track.getPointOnTrackByZ(z);

    // 結果を検証
    REQUIRE(p.z == Approx(z).epsilon(0.1f));
    REQUIRE(p.x == Approx(6.0f).epsilon(0.1f));
    REQUIRE(p.y == Approx(6.0f).epsilon(0.1f));
}

TEST_CASE("Track: Distance", "[track]") {
    // Track オブジェクトを作成
    Track track;
    point p1 = { 1, 0.0f, 0.0f, 0.0f, 0.0f };
    point p2 = { 2, 0.0f, 0.0f, 10.0f, 0.0f };
    track.createTrackFromPoints(p1, p2);

    // 点を作成
    point p = { 3, 0.0f, 1.0f, 0.0f, 0.0f };

    // 点と直線との距離を計算
    float dist = track.distance(p);

    // 結果を検証
    REQUIRE(dist == Approx(1.0f).epsilon(0.001f));
}

TEST_CASE("Track: Linear Fit", "[track][fit]") {
    // テスト用の点群を作成
    std::vector<point> points = {
        {1, 1.0f, 1.0f, 1.0f, 0.0f},
        {2, 2.0f, 2.0f, 2.0f, 0.0f},
        {3, 3.0f, 3.0f, 3.0f, 0.0f},
        {4, 4.0f, 4.0f, 4.0f, 0.0f}
    };

    // 線形フィットを実行
    Track track = linearFit(points);

    // 結果を検証
    REQUIRE(track.getPoint1().z == Approx(0.0f).epsilon(0.1f));
    REQUIRE(track.getPoint2().z == Approx(100.0f).epsilon(0.1f));
    REQUIRE(track.getTx() == Approx(1.0).epsilon(0.1f));
    REQUIRE(track.getTy() == Approx(1.0).epsilon(0.1f));
}

TEST_CASE("Track: Linear Fit Fixed Point", "[track][fit]") {
    // テスト用の点群を作成
    std::vector<point> points = {
        {1, 1.0f, 1.0f, 1.0f, 0.0f},
        {2, 2.0f, 2.0f, 2.0f, 0.0f},
        {3, 3.0f, 3.0f, 3.0f, 0.0f},
        {4, 4.0f, 4.0f, 4.0f, 0.0f}
    };

    // 固定点を指定
    point fixedPoint = {0, 0.0f, 0.0f, 0.0f, 0.0f};

    // 線形フィットを実行
    Track track = linearFitFixedPoint(points, fixedPoint);

    // 結果を検証
    REQUIRE(track.getPoint1().z == Approx(0.0f).epsilon(0.1f));
    REQUIRE(track.getPoint2().z == Approx(4.0f).epsilon(0.1f));
    REQUIRE(track.getTx() == Approx(1.0f).epsilon(0.1f));
    REQUIRE(track.getTy() == Approx(1.0f).epsilon(0.1f));
}


TEST_CASE("Track: Linear Fit Fixed Point - Clean Line with Offset Fixed Point", "[track][fit]") {
    std::vector<point> points;

    // 完全な直線上の点群 (x = 2z, y = z)
    for (int i = 0; i <= 5; ++i) {
        float z = static_cast<float>(i);
        float x = 2.0f * z;
        float y = 1.0f * z;
        points.push_back({i, x, y, z, 0.0f});
    }

    // 固定点：直線上の z=1 の点 (2.0, 1.0, 1.0) を少しだけずらす
    point fixedPoint = {999, 2.2f, 0.9f, 1.0f, 0.0f}; // x+0.2, y-0.1 のずれ

    // フィット実行
    Track track = linearFitFixedPoint(points, fixedPoint);

    // 固定点を通っていることの確認
    REQUIRE(track.getPoint1().x == Approx(fixedPoint.x).epsilon(1e-4));
    REQUIRE(track.getPoint1().y == Approx(fixedPoint.y).epsilon(1e-4));
    REQUIRE(track.getPoint1().z == Approx(fixedPoint.z).epsilon(1e-4));

    // tx, ty が理想の傾き（2, 1）に近いことを確認（完全一致ではないが近似）
    REQUIRE(track.getTx() == Approx(2.0f).epsilon(0.05f));
    REQUIRE(track.getTy() == Approx(1.0f).epsilon(0.05f));
    REQUIRE(track.getPointOnTrackByZ(track.getPoint1().z).x == Approx(fixedPoint.x).epsilon(1e-4));
    REQUIRE(track.getPointOnTrackByZ(track.getPoint1().z).y == Approx(fixedPoint.y).epsilon(1e-4));
    REQUIRE(track.getPointOnTrackByZ(track.getPoint1().z).z == Approx(fixedPoint.z).epsilon(1e-4));
    
}
