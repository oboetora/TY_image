#ifndef LINE_DETECTION_H
#define LINE_DETECTION_H

#include "Track/Track.h"
#include "PointCloud/PointCloud.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <functional> // ← これを追加

using LineCandidateCut = std::function<bool(const point&, const point&)>;


// 2点間の距離を計算する関数
inline float calcDistance(const point& p1, const point& p2) {
    return sqrt(pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2) + pow(p1.z - p2.z, 2));
}

// 2つのベクトルを引き算する関数
inline point subtract(const point& p1, const point& p2) {
    return { 0, p1.x - p2.x, p1.y - p2.y, p1.z - p2.z, 0.0f };
}

// ベクトルを正規化する関数
inline point normalize(const point& p) {
    float magnitude = sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
    if (magnitude == 0.0f) {
        return {0, 0.0f, 0.0f, 0.0f, 0.0f}; // 長さが 0 の場合は零ベクトルを返す
    }
    return {0, p.x / magnitude, p.y / magnitude, p.z / magnitude, 0.0f};
}

inline bool isPointInsideCylinder(const point& current_point, const point& origin, const point& direction, float cylinderRadius) {
    // directionは正規化されている前提
    // 点P = current_point, 線分上の点A = origin, 方向ベクトルd = direction
    float px = current_point.x - origin.x;
    float py = current_point.y - origin.y;
    float pz = current_point.z - origin.z;

    // (P - A)ベクトル
    float vx = px;
    float vy = py;
    float vz = pz;

    // (P - A)とdの外積
    float cross_x = vy * direction.z - vz * direction.y;
    float cross_y = vz * direction.x - vx * direction.z;
    float cross_z = vx * direction.y - vy * direction.x;

    // 外積の大きさ
    float cross_norm = sqrt(cross_x * cross_x + cross_y * cross_y + cross_z * cross_z);

    // directionは正規化済みなので割る必要なし
    float distance = cross_norm;

    return distance <= cylinderRadius;
}



inline std::vector<std::vector<point>> LineDetection(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc = nullptr // デフォルトはカットなし
) {
    std::vector<std::vector<point>> detectedLines;
    std::vector<bool> excluded_indices(cloud.getSize(), false);

    std::vector<int> all_indices(cloud.getSize());
    for (size_t i = 0; i < cloud.getSize(); ++i) {
        all_indices[i] = static_cast<int>(i);
    }

    for (size_t i = 0; i < all_indices.size(); ++i) {
        if (excluded_indices[all_indices[i]]) continue;
        for (size_t j = i + 1; j < all_indices.size(); ++j) {
            if (excluded_indices[all_indices[j]]) continue;

            int index1 = all_indices[i];
            int index2 = all_indices[j];
            const point& point1 = cloud.getPoints()[index1];
            const point& point2 = cloud.getPoints()[index2];

            // --- カット条件をここで適用 ---
            if (cutFunc && !cutFunc(point1, point2)) continue;

            point origin = point1;
            point direction = normalize(subtract(point2, point1));
            std::vector<point> inlier_points;
            std::vector<int> inlier_indices;

            for (size_t k = 0; k < cloud.getSize(); ++k) {
                if (excluded_indices[k]) continue;
                const point& current_point = cloud.getPoints()[k];
                if (isPointInsideCylinder(current_point, origin, direction, cylinderRadius)) {
                    inlier_points.push_back(current_point);
                    inlier_indices.push_back(static_cast<int>(k));
                }
            }

            if (inlier_points.size() >= minInliers) {
                detectedLines.push_back(inlier_points);
                for (int inlier_index : inlier_indices) {
                    excluded_indices[inlier_index] = true;
                }
            }
        }
    }
    return detectedLines;
}


#endif // LINE_DETECTION_H