#ifndef CLUSTERTOP_POINTCLOUD_H
#define CLUSTERTOP_POINTCLOUD_H

#include "Cluster/Cluster.h"
#include "PointCloud/PointCloud.h"

class ClusterToPointCloud {
public:
    ClusterToPointCloud(float _xpitch, float _ypitch, float _zpitch) : xpitch(_xpitch), ypitch(_ypitch), zpitch(_zpitch) {};
    ~ClusterToPointCloud() = default;

    // 重心を使用して PointCloud を生成する
    PointCloud convertToPointCloudByCentroid(const std::vector<Cluster>& clusters);

    // Z スライスの重心を使用して PointCloud を生成する
    PointCloud convertToPointCloudByZSliceCentroid(const std::vector<Cluster>& clusters);

private:
    float xpitch;
    float ypitch;
    float zpitch;

    // 座標変換ヘルパー関数 (必要に応じて)
    point transformVoxelToPhysical(const point& p) const {
        point output;
        output.id = p.id;
        output.x = p.x * xpitch;
        output.y = p.y * ypitch;
        output.z = p.z * zpitch;
        output.value = p.value;
        return output;
    }
};

#endif