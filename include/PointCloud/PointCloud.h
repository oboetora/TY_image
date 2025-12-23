#ifndef POINTCLOUD_H
#define POINTCLOUD_H

#include <vector>
#include <limits>   // std::numeric_limits
#include <algorithm> // std::sort
#include "utility.h"

class PointCloud {
public:
    PointCloud();
    ~PointCloud() = default;

    // 点群に点を追加する
    void addPoint(const point& p);

    // 点群から点を削除する
    bool removePoint(int id);

    // ID を指定して点を取得する
    const point* getPoint(int id) const;
    point* getPoint(int id) ;

    // 点群内の点の数を取得する
    size_t getSize() const { return points.size(); }

    // 全ての点を返す
    const std::vector<point>& getPoints() const { return points; }
    std::vector<point>& getPoints() { return points; }

    //点群の重心を出す
    point getCOG();

    //指定した範囲内の点を取得する
    PointCloud getPointsInRange(float xmin, float xmax, float ymin, float ymax, float zmin, float zmax) const {
        PointCloud inRangePoints;
        for (const auto& p : points) {
            if (p.x >= xmin && p.x <= xmax &&
                p.y >= ymin && p.y <= ymax &&
                p.z >= zmin && p.z <= zmax) {
                inRangePoints.addPoint(p);
            }
        }
        return inRangePoints;
    }

private:
    std::vector<point> points; // 点群の点を格納するベクトル
};

#endif