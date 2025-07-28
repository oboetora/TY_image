#ifndef CLUSTERING_H
#define CLUSTERING_H

#include "Image/ImageND.h"
#include "Cluster/Cluster.h"

#include <stack>
#include <tuple>
#include <vector>
#include <algorithm>

#define CLST_DFS 0


// 深さ優先探索 (DFS) を反復処理で行う関数
void dfsIterative3D(int startX, int startY, int startZ, const ImageND& inputImage,
    std::vector<voxel>& currentCluster,
    std::vector<std::vector<std::vector<bool>>>& visited, float threshold) {

    int width = inputImage.width;
    int height = inputImage.height;
    int depth = inputImage.depth;
    std::stack<std::tuple<int, int, int>> stack;
    stack.push({ startX, startY, startZ });

    while (!stack.empty()) {
        std::tuple<int, int, int> current = stack.top();
        stack.pop();

        int x = std::get<0>(current);
        int y = std::get<1>(current);
        int z = std::get<2>(current);

        if (x < 0 || x >= width || y < 0 || y >= height || z < 0 || z >= depth) continue;
        if (visited[z][y][x]) continue;
        if (inputImage.at(x, y, z) <= threshold) continue;

        visited[z][y][x] = true;
        currentCluster.push_back({ x, y, z, inputImage.at(x, y, z) });

        // 周囲 26 マスを探索
        for (int dz = -1; dz <= 1; ++dz) {
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0 && dz == 0) continue;
                    stack.push({ x + dx, y + dy, z + dz });
                }
            }
        }
    }
}




std::vector<Cluster> Clustering(const ImageND& inputImage, float threshold, int method = CLST_DFS) {

    std::vector<Cluster> clusters;
    // 画像サイズを取得
    int width = inputImage.width;
    int height = inputImage.height;
    int depth = inputImage.depth;
    if(method == CLST_DFS){
        // 訪問済みフラグを初期化
        std::vector<std::vector<std::vector<bool>>> visited(
            depth, std::vector<std::vector<bool>>(height, std::vector<bool>(width, false)));
        // クラスタ ID を初期化
        int clusterId = 0;

        // 画像全体をスキャン
        for (int z = 0; z < depth; ++z) {
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    // まだ訪問しておらず、閾値を超えるピクセルを見つけた場合
                    if (!visited[z][y][x] && inputImage.at(x, y, z) > threshold) {
                        // 新しいクラスタを作成
                        Cluster cluster;

                        // 深さ優先探索 (DFS) を実行して、クラスタを拡張
                        std::vector<voxel> currentCluster;
                        dfsIterative3D(x, y, z, inputImage, currentCluster, visited, threshold);

                        // クラスタにボクセルを追加
                        for (int n = 0; n < currentCluster.size(); n++) {
                            voxel v = currentCluster[n];
                            cluster.addVoxel(v);
                        }
                        // クラスタが空でない場合、クラスタリストに追加
                        if (cluster.getSize() > 0) {
                            clusters.push_back(cluster);
                        }
                    }
                }
            }
        }
        return clusters;
    }
    else
    {
        std::cerr << "This method is not implemented. returned cluster is null" << std::endl;
    }
    
    return clusters;
}


#endif //CLUSTERING_H