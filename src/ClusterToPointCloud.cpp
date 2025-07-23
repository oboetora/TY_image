#include "ClusterToPointCloud/ClusterToPointCloud.h"  // ヘッダーファイルを修正


PointCloud ClusterToPointCloud::convertToPointCloudByCentroid(const std::vector<Cluster>& clusters) {
    PointCloud pointCloud;
    for (const auto& cluster : clusters) {
        point cog = cluster.getCOG();
        // 座標変換
        cog = transformVoxelToPhysical(cog);
        pointCloud.addPoint(cog);
    }
    return pointCloud;
}

PointCloud ClusterToPointCloud::convertToPointCloudByZSliceCentroid(const std::vector<Cluster>& clusters) {
    PointCloud pointCloud;
    for (const auto& cluster : clusters) {
        std::vector<point> zCentroids = cluster.getCOGProfile();
        for (const auto& zCentroid : zCentroids) {
            // 座標変換
            point transformedZCentroid = transformVoxelToPhysical(zCentroid);
            pointCloud.addPoint(transformedZCentroid);
        }
    }
    return pointCloud;
}