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

private:
    std::vector<point> points; // 点群の点を格納するベクトル
};

#endif