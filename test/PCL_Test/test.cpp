#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "PointCloud/PointCloud.h" // PointCloud クラスのヘッダー
#include "ClusterToPointCloud/ClusterToPointCloud.h"
#include "Cluster/Cluster.h"


TEST_CASE("PointCloud: Add and Get Size", "[pointcloud]") {
    // PointCloud オブジェクトを作成
    PointCloud cloud;

    // 点を作成
    point p1 = {1, 1.0f, 2.0f, 3.0f, 0.0f};
    point p2 = {2, 4.0f, 5.0f, 6.0f, 0.0f};

    // 点群に点を追加
    cloud.addPoint(p1);
    cloud.addPoint(p2);

    // サイズを検証
    REQUIRE(cloud.getSize() == 2);
}

TEST_CASE("PointCloud: Remove Point", "[pointcloud]") {
    // PointCloud オブジェクトを作成
    PointCloud cloud;

    // 点を作成
    point p1 = {1, 1.0f, 2.0f, 3.0f, 0.0f};
    point p2 = {2, 4.0f, 5.0f, 6.0f, 0.0f};
    point p3 = {3, 7.0f, 8.0f, 9.0f, 0.0f};

    // 点群に点を追加
    cloud.addPoint(p1);
    cloud.addPoint(p2);
    cloud.addPoint(p3);

    // 点を削除
    bool removed = cloud.removePoint(2);

    // 結果を検証
    REQUIRE(removed == true);
    REQUIRE(cloud.getSize() == 2);

    // 存在しない ID を削除
    removed = cloud.removePoint(4);
    REQUIRE(removed == false);
    REQUIRE(cloud.getSize() == 2);
}

TEST_CASE("PointCloud: Get Point", "[pointcloud]") {
    // PointCloud オブジェクトを作成
    PointCloud cloud;

    // 点を作成
    point p1 = {1, 1.0f, 2.0f, 3.0f, 0.0f};
    point p2 = {2, 4.0f, 5.0f, 6.0f, 0.0f};
    point p3 = {3, 7.0f, 8.0f, 9.0f, 0.0f};

    // 点群に点を追加
    cloud.addPoint(p1);
    cloud.addPoint(p2);
    cloud.addPoint(p3);

    // 点を取得
    const point* p = cloud.getPoint(2);

    // 結果を検証
    REQUIRE(p != nullptr);
    REQUIRE(p->x == Approx(4.0f).epsilon(0.1f));
    REQUIRE(p->y == Approx(5.0f).epsilon(0.1f));
    REQUIRE(p->z == Approx(6.0f).epsilon(0.1f));

    // 存在しない ID を取得
    p = cloud.getPoint(4);
    REQUIRE(p == nullptr);
}


TEST_CASE("ClusterToPointCloud: convertToPointCloudByCentroid transforms coordinates", "[ClusterToPointCloud]") {
    // Arrange
    ClusterToPointCloud converter(0.3f, 0.3f, 2.0f); // xpitch, ypitch, zpitch
    std::vector<Cluster> clusters;
    Cluster cluster;
    voxel vox1 = { 1, 1, 1, 1.0f };
    voxel vox2 = { 2, 1, 1, 1.0f };
    voxel vox3 = { 1, 2, 1, 1.0f };
    voxel vox4 = { 1, 1, 2, 1.0f };
    voxel vox5 = { 2, 2, 1, 1.0f };
    voxel vox6 = { 1, 2, 2, 1.0f };
    voxel vox7 = { 2, 1, 2, 1.0f };
    voxel vox8 = { 2, 2, 2, 1.0f };
    cluster.addVoxel(vox1);
    cluster.addVoxel(vox2);
    cluster.addVoxel(vox3);
    cluster.addVoxel(vox4);
    cluster.addVoxel(vox5);
    cluster.addVoxel(vox6);
    cluster.addVoxel(vox7);
    cluster.addVoxel(vox8);
    clusters.push_back(cluster);

    // Act
    PointCloud pointCloud = converter.convertToPointCloudByCentroid(clusters);

    // Assert
    REQUIRE(pointCloud.getSize() == 1);
    point p = pointCloud.getPoints()[0];
    REQUIRE(p.x == Approx(0.45f));
    REQUIRE(p.y == Approx(0.45f));
    REQUIRE(p.z == Approx(3.0f));
}


TEST_CASE("ClusterToPointCloud: convertToPointCloudByZSliceCentroid transforms coordinates", "[ClusterToPointCloud]") {
    // Arrange
    ClusterToPointCloud converter(0.3f, 0.3f, 2.0f); // xpitch, ypitch, zpitch
    std::vector<Cluster> clusters;
    Cluster cluster;
    voxel vox1 = { 1, 1, 1, 1.0f };
    voxel vox2 = { 2, 1, 1, 1.0f };
    voxel vox3 = { 1, 2, 1, 1.0f };
    voxel vox4 = { 1, 1, 2, 1.0f };
    voxel vox5 = { 2, 2, 1, 1.0f };
    voxel vox6 = { 1, 2, 2, 1.0f };
    voxel vox7 = { 2, 1, 2, 1.0f };
    voxel vox8 = { 2, 2, 2, 1.0f };
    cluster.addVoxel(vox1);
    cluster.addVoxel(vox2);
    cluster.addVoxel(vox3);
    cluster.addVoxel(vox4);
    cluster.addVoxel(vox5);
    cluster.addVoxel(vox6);
    cluster.addVoxel(vox7);
    cluster.addVoxel(vox8);
    clusters.push_back(cluster);

    // Act
    PointCloud pointCloud = converter.convertToPointCloudByZSliceCentroid(clusters);

    // Assert
    REQUIRE(pointCloud.getSize() == 2);
    point p = pointCloud.getPoints()[0];
    REQUIRE(p.x == Approx(0.45f));
    REQUIRE(p.y == Approx(0.45f));
    REQUIRE(p.z == Approx(2.0f));
    point p2 = pointCloud.getPoints()[1];
    REQUIRE(p2.x == Approx(0.45f));
    REQUIRE(p2.y == Approx(0.45f));
    REQUIRE(p2.z == Approx(4.0f));
    
}