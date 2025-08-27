#include "PointCloud/PointCloud.h"
#include <algorithm>

PointCloud::PointCloud() {}

void PointCloud::addPoint(const point& p) {
    points.push_back(p);
}

bool PointCloud::removePoint(int id) {
    for (size_t i = 0; i < points.size(); ++i) {
        if (points[i].id == id) {
            points.erase(points.begin() + i);
            return true; // 削除成功
        }
    }
    return false; // ID が見つからなかった
}

const point* PointCloud::getPoint(int id) const {
    for (const auto& p : points) {
        if (p.id == id) {
            return &p;
        }
    }
    return nullptr; // ID が見つからなかった
}


point* PointCloud::getPoint(int id) {
    for (auto& p : points) {
        if (p.id == id) {
            return &p;
        }
    }
    return nullptr; // ID が見つからなかった
}