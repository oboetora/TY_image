#define CATCH_CONFIG_ENABLE_BENCHMARKING
#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"
#include "Image/ImageND.h"
#include "SurfaceDetection/SurfaceDetection.h"

#include <random>

TEST_CASE("Cluster: Add Voxel and Get Size", "[cluster]") {
    Cluster cluster;
    voxel v1 = {1, 2, 3, 4.0f};
    voxel v2 = {4, 5, 6, 7.0f};

    cluster.addVoxel(v1);
    cluster.addVoxel(v2);

    REQUIRE(cluster.getSize() == 2);
}

TEST_CASE("Cluster: Get COG", "[cluster]") {
    Cluster cluster;
    voxel v1 = {0, 0, 0, 1.0f};
    voxel v2 = {1, 1, 1, 1.0f};

    cluster.addVoxel(v1);
    cluster.addVoxel(v2);

    point cog = cluster.getCOG();

    REQUIRE(cog.x == Approx(0.5f));
    REQUIRE(cog.y == Approx(0.5f));
    REQUIRE(cog.z == Approx(0.5f));
    REQUIRE(cog.value == Approx(2.0f));
}

TEST_CASE("Cluster: Get COG Empty Cluster", "[cluster]") {
    Cluster cluster;

    point cog = cluster.getCOG();

    REQUIRE(cog.x == Approx(0.0f));
    REQUIRE(cog.y == Approx(0.0f));
    REQUIRE(cog.z == Approx(0.0f));
    REQUIRE(cog.value == Approx(0.0f));
}

TEST_CASE("Cluster: Get Height Width Depth", "[cluster]") {
    Cluster cluster;
    voxel v1 = {0, 0, 0, 1.0f};
    voxel v2 = {2, 3, 4, 1.0f};

    cluster.addVoxel(v1);
    cluster.addVoxel(v2);

    REQUIRE(cluster.getHeight() == 4);
    REQUIRE(cluster.getWidth() == 3);
    REQUIRE(cluster.getDepth() == 5);
}

TEST_CASE("Cluster: Get COG Profile", "[cluster]") {
    Cluster cluster;
    voxel v1 = {0, 0, 0, 1.0f};
    voxel v2 = {1, 1, 0, 1.0f};
    voxel v3 = {2, 2, 1, 1.0f};

    cluster.addVoxel(v1);
    cluster.addVoxel(v2);
    cluster.addVoxel(v3);

    std::vector<point> profile = cluster.getCOGProfile();

    REQUIRE(profile.size() == 2);
    REQUIRE(profile[0].x == Approx(0.5f));
    REQUIRE(profile[0].y == Approx(0.5f));
    REQUIRE(profile[0].z == Approx(0.0f));
    REQUIRE(profile[1].x == Approx(2.0f));
    REQUIRE(profile[1].y == Approx(2.0f));
    REQUIRE(profile[1].z == Approx(1.0f));
}

TEST_CASE("Cluster: GetData", "[cluster]") {
    Cluster cluster;
    voxel v1 = {1, 2, 3, 4.0f};
    voxel v2 = {4, 5, 6, 7.0f};
    cluster.addVoxel(v1);
    cluster.addVoxel(v2);

    const std::vector<voxel>& data = cluster.getData();
    REQUIRE(data[0].x == 1);
    REQUIRE(data[1].x == 4);
}

TEST_CASE("Cluster: Add Voxel Performance with Reserve", "[cluster][performance]") {
    Cluster cluster;
    cluster.getData().reserve(1000); // 事前にメモリを確保

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, 100);

    BENCHMARK("Add 1000 voxels with Reserve") {
        for (int i = 0; i < 1000; ++i) {
            voxel v = {distrib(gen), distrib(gen), distrib(gen), (float)distrib(gen)};
            cluster.addVoxel(v);
        }
    };
}

TEST_CASE("Cluster: Save and Load Clusters", "[cluster][io]") {
    // クラスタを生成
    std::vector<Cluster> clusters;
    for (int i = 0; i < 3; ++i) {
        Cluster cluster;
        for (int j = 0; j < 10; ++j) {
            voxel v = {i * 10 + j, i * 10 + j + 1, i * 10 + j + 2, (float)i * 10 + j + 3};
            cluster.addVoxel(v);
        }
        clusters.push_back(cluster);
    }

    // ファイルに保存
    std::string filename = "test_clusters.clst";
    bool saved = SaveClusters(clusters, filename);
    REQUIRE(saved == true);

    // ファイルから読み込む
    std::vector<Cluster> loadedClusters = LoadClusters(filename);

    // 検証
    REQUIRE(loadedClusters.size() == clusters.size());
    for (int i = 0; i < clusters.size(); ++i) {
        REQUIRE(loadedClusters[i].getSize() == clusters[i].getSize());
        const std::vector<voxel>& originalVoxels = clusters[i].getData();
        const std::vector<voxel>& loadedVoxels = loadedClusters[i].getData();
        for (int j = 0; j < originalVoxels.size(); ++j) {
            REQUIRE(loadedVoxels[j].x == originalVoxels[j].x);
            REQUIRE(loadedVoxels[j].y == originalVoxels[j].y);
            REQUIRE(loadedVoxels[j].z == originalVoxels[j].z);
            REQUIRE(loadedVoxels[j].value == Approx(originalVoxels[j].value));
        }
    }
}

TEST_CASE("Cluster: Save and Load Empty Clusters", "[cluster][io]") {
    // 空のクラスタを生成
    std::vector<Cluster> clusters;

    // ファイルに保存
    std::string filename = "test_empty_clusters.clst";
    bool saved = SaveClusters(clusters, filename);
    REQUIRE(saved == true);

    // ファイルから読み込む
    std::vector<Cluster> loadedClusters = LoadClusters(filename);

    // 検証
    REQUIRE(loadedClusters.empty());
}

TEST_CASE("Cluster: Load Nonexistent File", "[cluster][io]") {
    // 存在しないファイルから読み込む
    std::string filename = "nonexistent_file.clst";
    std::vector<Cluster> loadedClusters = LoadClusters(filename);

    // 検証
    REQUIRE(loadedClusters.empty());
}



TEST_CASE("Clustering: Basic Clustering Test", "[clustering]") {
    // テスト用の ImageND オブジェクトを作成
    ImageND image(5, 5, 1); // 幅 5, 高さ 5, 奥行き 1 の画像
    // データを初期化 (例: 中央にクラスタを作成)
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            if (x >= 1 && x <= 3 && y >= 1 && y <= 3) {
                image.at(x, y) = 100.0f; // クラスタの輝度値
            } else {
                image.at(x, y) = 10.0f; // 背景の輝度値
            }
        }
    }

    // クラスタリングを実行
    std::vector<Cluster> clusters = Clustering(image, 50); // 閾値 50

    // 結果を検証
    REQUIRE(clusters.size() == 1); // クラスタは 1 つだけのはず
    REQUIRE(clusters[0].getSize() == 9); // クラスタのサイズは 9 (3x3) のはず

    // クラスタの重心を検証 (オプション)
    point cog = clusters[0].getCOG();
    REQUIRE(cog.x == Approx(2.0f));
    REQUIRE(cog.y == Approx(2.0f));
}

TEST_CASE("Clustering: No Cluster Test", "[clustering]") {
    // テスト用の ImageND オブジェクトを作成
    ImageND image(5, 5, 1); // 幅 5, 高さ 5, 奥行き 1 の画像
    // データを初期化 (すべて背景)
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            image.at(x, y) = 10.0f; // 背景の輝度値
        }
    }

    // クラスタリングを実行
    std::vector<Cluster> clusters = Clustering(image, 50); // 閾値 50

    // 結果を検証
    REQUIRE(clusters.empty()); // クラスタは存在しないはず
}

TEST_CASE("Clustering: Multiple Clusters Test", "[clustering]") {
    // テスト用の ImageND オブジェクトを作成
    ImageND image(7, 7, 1);
    // データを初期化 (複数のクラスタを作成)
    for (int y = 0; y < image.height; ++y) {
        for (int x = 0; x < image.width; ++x) {
            if ((x >= 1 && x <= 2 && y >= 1 && y <= 2) ||
                (x >= 4 && x <= 5 && y >= 4 && y <= 5)) {
                image.at(x, y) = 100.0f; // クラスタの輝度値
            } else {
                image.at(x, y) = 10.0f; // 背景の輝度値
            }
        }
    }

    // クラスタリングを実行
    std::vector<Cluster> clusters = Clustering(image, 50); // 閾値 50

    // 結果を検証
    REQUIRE(clusters.size() == 2); // クラスタは 2 つのはず
    REQUIRE(clusters[0].getSize() == 4); // 各クラスタのサイズは 4 (2x2) のはず
    REQUIRE(clusters[1].getSize() == 4);
}


TEST_CASE("Clustering: 3D Clusters Test", "[clustering]") {
    // テスト用の ImageND オブジェクトを作成
    ImageND image(7, 7, 7);
    // データを初期化 (複数のクラスタを作成)
    for(int z = 0;z < image.depth; ++z){
        for (int y = 0; y < image.height; ++y) {
            for (int x = 0; x < image.width; ++x) {
                if ((x >= 1 && x <= 2 && y >= 1 && y <= 2 && z >= 1 && z <= 2) ||
                    (x >= 4 && x <= 5 && y >= 4 && y <= 5&& z >= 4 && z <= 5)) {
                    image.at(x, y, z) = 100.0f; // クラスタの輝度値
                } else {
                    image.at(x, y, z) = 10.0f; // 背景の輝度値
                }
            }
        }
    }
   

    // クラスタリングを実行
    std::vector<Cluster> clusters = Clustering(image, 50); // 閾値 50

    // 結果を検証
    REQUIRE(clusters.size() == 2); // クラスタは 2 つのはず
    REQUIRE(clusters[0].getSize() == 8); // 各クラスタのサイズは 4 (2x2) のはず
    REQUIRE(clusters[1].getSize() == 8);
    REQUIRE(clusters[0].getDepth() == 2);
    REQUIRE(clusters[1].getDepth() == 2);

}



TEST_CASE("Clustering: Performance Test", "[clustering][performance]") {
    // 大規模な ImageND オブジェクトを作成
    int width = 30;
    int height = 30;
    int depth = 10;
    ImageND image(width, height, depth);

    // ランダムなデータで初期化
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0, 200);

    for (int z = 0; z < depth; ++z) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                image.at(x, y, z) = (float)distrib(gen);
            }
        }
    }

    // クラスタリングのパフォーマンスを計測
    BENCHMARK("Clustering Large Image") {
        Clustering(image, 100); // 閾値 100
    };
}