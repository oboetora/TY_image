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

point PointCloud::getCOG()
{
    point c = {0, 0, 0, 0, 0};  // 結果（value は総和にするか後で使わないなら0）

    double sumW = 0.0;
    double sx = 0.0, sy = 0.0, sz = 0.0;

    for (const auto& p : points) {
        double w = p.value;  // 重み

        sx += p.x * w;
        sy += p.y * w;
        sz += p.z * w;

        sumW += w;
    }

    if (sumW > 0.0) {
        c.x = sx / sumW;
        c.y = sy / sumW;
        c.z = sz / sumW;
    }

    c.value = sumW;  // 総重みを入れたいならここに記録（不要なら消してOK）

    return c;
}

