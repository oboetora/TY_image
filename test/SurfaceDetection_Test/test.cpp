#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Image/ImageND.h"
#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"
#include "SurfaceDetection/SurfaceDetection.h"

#include <random>

// 浮動小数点数の比較に使用する許容誤差
const float EPSILON = 0.1f;

TEST_CASE("SurfaceDetection: Cluster Distribution Test - Detailed", "[surfacedetection]") {
   // テスト用の ImageND オブジェクトを作成
    int width = 100;
    int height = 100;
    int depth = 100; // 奥行きを 100 に変更
    ImageND image(width, height, depth);

    // テストデータを生成: 複数のクラスタを生成
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, 50);
    float clusterIntensity = 200.0f; // クラスタの輝度値
    float backgroundIntensity = 50.0f; // 背景の輝度値
    int clusterRadius = 5;   // クラスタの半径
    int numClusters = 50;    // 生成するクラスタの数を 15 に変更

    // 各クラスタの位置をランダムに生成
    std::vector<std::tuple<int, int, int>> clusterPositions;
    for (int i = 0; i < numClusters; ++i) {
        int x = distrib(gen) + clusterRadius; // クラスタが画像からはみ出さないように調整
        int y = distrib(gen) + clusterRadius;
        int z = distrib(gen) + clusterRadius;
        clusterPositions.emplace_back(x, y, z);
    }

    // 画像データを初期化
    for (int z = 0; z < depth; ++z) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                bool isClusterPixel = false;
                for (const auto& pos : clusterPositions) {
                    int cx = std::get<0>(pos);
                    int cy = std::get<1>(pos);
                    int cz = std::get<2>(pos);
                    float distance = sqrt(pow(x - cx, 2) + pow(y - cy, 2) + pow(z - cz, 2));
                    if (distance < clusterRadius) {
                        isClusterPixel = true;
                        break;
                    }
                }

                if (isClusterPixel) {
                    image.at(x, y, z) = clusterIntensity + (float)distrib(gen); // クラスタ
                } else {
                    image.at(x, y, z) = backgroundIntensity + (float)distrib(gen); // 背景
                }
            }
        }
    }

    // パラメータ設定
    float zpitch = 1.0f;
    int bins = 10; // ビン数を調整
    int clusteringThreshold = 100;
    int nclusterThreshold = 2; // 表面検出に必要な最小クラスタ数
    std::string outputfilename = "test_surface.png";
    std::string outputrootfile = "test_surface.root";
    int method = SurfaceDetection_ClusterDistribution;
    
    
    std::vector<Cluster> clusters = Clustering(image, clusteringThreshold, 0);

    SECTION("Clustering Stage") {
        // クラスタリングを実行

        // クラスタの数を検証
        std::cout << "Number of clusters: " << clusters.size() << std::endl;
        REQUIRE(clusters.size() >= numClusters / 2); // クラスタが少なくとも半分以上存在することを確認

        if (clusters.size() > 0) {
            std::cout << "Cluster 0 size: " << clusters[0].getSize() << std::endl;
            REQUIRE(clusters[0].getSize() > 0); // 最初のクラスタのサイズが 0 より大きいことを確認

            // 各クラスタの重心を検証 (Z 座標)
            point cog1 = clusters[0].getCOG();
            std::cout << "Cluster 0 COG: x=" << cog1.x << ", y=" << cog1.y << ", z=" << cog1.z << std::endl;
        }
    }

    SECTION("Surface Detection Stage") {
        // 表面検出を実行
        std::pair<float, float> surfaces = SurfaceDetection(clusters, image.depth, zpitch, bins, clusteringThreshold, nclusterThreshold, outputfilename, outputrootfile, method);

        // 結果を検証
        std::cout << "Surface 1: " << surfaces.first << std::endl;
        std::cout << "Surface 2: " << surfaces.second << std::endl;
    }
}