#ifndef CLUSTERTOP_POINTCLOUD_H
#define CLUSTERTOP_POINTCLOUD_H

#include "Cluster/Cluster.h"
#include "PointCloud/PointCloud.h"

class ClusterToPointCloud {
public:
    ClusterToPointCloud(float _xpitch, float _ypitch, float _zpitch, int minclstw, int minclsth, int minclstd)
     : xpitch(_xpitch), ypitch(_ypitch), zpitch(_zpitch), 
     minimumclusterwidth(minclstw), minimumclusterheight(minclsth), minimumclusterdepth(minclstd) {};
     
    ~ClusterToPointCloud() = default;

    // 重心を使用して PointCloud を生成する
    PointCloud convertToPointCloudByCentroid(const std::vector<Cluster>& clusters);

    // Z スライスの重心を使用して PointCloud を生成する
    PointCloud convertToPointCloudByZSliceCentroid(const std::vector<Cluster>& clusters);

    // 各クラスターのZスライスローカルピークを利用する
    PointCloud convertToPointCloudByZSlicePeaks(const std::vector<Cluster>& clusters);

private:
    float xpitch;
    float ypitch;
    float zpitch;
    int minimumclusterwidth = 3; // 最小クラスタ幅
    int minimumclusterheight = 3; // 最小クラスタ高さ
    int minimumclusterdepth = 5; // 最小クラスタ深さ

    // 座標変換ヘルパー関数 (必要に応じて)
    point transformVoxelToPhysical(const point& p) const;
};

#endif