#include "ClusterToPointCloud/ClusterToPointCloud.h"  // ヘッダーファイルを修正


PointCloud ClusterToPointCloud::convertToPointCloudByCentroid(const std::vector<Cluster>& clusters) {
    PointCloud pointCloud;
    for (const auto& cluster : clusters) {
        if(cluster.getWidth() < minimumclusterwidth &&
           cluster.getHeight() < minimumclusterheight ||
           cluster.getDepth() < minimumclusterdepth) {
            continue; // 最小サイズを満たさないクラスタはスキップ
        }
        point cog = cluster.getCOG();
        // 座標変換
        point physicalcog = transformVoxelToPhysical(cog);
        pointCloud.addPoint(physicalcog);
    }
    return pointCloud;
}

PointCloud ClusterToPointCloud::convertToPointCloudByZSliceCentroid(const std::vector<Cluster>& clusters) {
    PointCloud pointCloud;
    int clusterID = 0;
    for (const auto& cluster : clusters) {
        if(cluster.getWidth() < minimumclusterwidth &&
           cluster.getHeight() < minimumclusterheight ||
           cluster.getDepth() < minimumclusterdepth) {
            continue; // 最小サイズを満たさないクラスタはスキップ
        }
        std::vector<point> zCentroids = cluster.getCOGProfile();
        for (const auto& zCentroid : zCentroids) {
            // 座標変換
            point transformedZCentroid = transformVoxelToPhysical(zCentroid);
            transformedZCentroid.id = clusterID;
            pointCloud.addPoint(transformedZCentroid);
        }
        clusterID++;
    }
    return pointCloud;
}



point ClusterToPointCloud::transformVoxelToPhysical(const point& p) const {
    point output;
    output.id = p.id;
    output.x = p.x * xpitch;
    output.y = p.y * ypitch;
    output.z = p.z * zpitch;
    output.value = p.value;
    return output;
}
