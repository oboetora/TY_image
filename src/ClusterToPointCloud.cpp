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



PointCloud ClusterToPointCloud::convertToPointCloudByZSlicePeaks(const std::vector<Cluster>& clusters){
    PointCloud output;
    for(int i = 0;i < clusters.size();i++){
        if(clusters[i].getWidth() < minimumclusterwidth &&
           clusters[i].getHeight() < minimumclusterheight ||
           clusters[i].getDepth() < minimumclusterdepth) {
            continue; // 最小サイズを満たさないクラスタはスキップ
        }

        //Zプロファイルを取得
        std::vector<point> zCentroids = clusters[i].getCOGProfile();

        //ローカルピークのみを保持していく
        int npoint = 0;
        for(int z = 1; z < zCentroids.size(); z++){

            point prev = transformVoxelToPhysical(zCentroids[z-1]);
            point curr = transformVoxelToPhysical(zCentroids[z]);
            point next = transformVoxelToPhysical(zCentroids[z+1]);
            if(curr.value > prev.value && curr.value > next.value){
                PointCloud peakaround;
                peakaround.addPoint(prev);
                peakaround.addPoint(curr);
                peakaround.addPoint(next);
                
                point peakCOG = peakaround.getCOG();
                peakCOG.id = npoint;
                //重心計算
                output.addPoint(peakCOG);
                npoint++;

                // std::cout << "Cluster " << i << " x:" << peakCOG.x << " y:" << peakCOG.y << " z:" << peakCOG.z << std::endl;
            }
        }
    }
    return output;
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
