#include "Line3D/Track.h"
#include "LineDetection/LineDetection.h"
#include "Line3D/PointCloud.h"
#include <vector>
#include <cmath>
#include <algorithm>

// 2点間の距離を計算する関数
float calcDistance(const point& p1, const point& p2) {
    return sqrt(pow(p1.x - p2.x, 2) + pow(p1.y - p2.y, 2) + pow(p1.z - p2.z, 2));
}

// 2つのベクトルを引き算する関数
point subtract(const point& p1, const point& p2) {
    return { 0, p1.x - p2.x, p1.y - p2.y, p1.z - p2.z, 0.0f };
}

// ベクトルを正規化する関数
point normalize(const point& p) {
    float magnitude = sqrt(p.x * p.x + p.y * p.y + p.z * p.z);
    if (magnitude == 0.0f) {
        return {0, 0.0f, 0.0f, 0.0f, 0.0f}; // 長さが 0 の場合は零ベクトルを返す
    }
    return {0, p.x / magnitude, p.y / magnitude, p.z / magnitude, 0.0f};
}

// ある点が、指定された円柱の中にあるかどうかを判定する関数
bool isPointInsideCylinder(const point& current_point, const point& origin, const point& direction, float cylinderRadius) {
	float point_x = current_point.x - origin.x;
	float point_y = current_point.y - origin.y;
	float point_z = current_point.z - origin.z;

	float a2 = direction.x * direction.x;
	float b2 = direction.y * direction.y;
	float c2 = direction.z * direction.z;

	float a = direction.x;
	float b = direction.y;
	float c = direction.z;

	float distance = sqrt(pow((a2 + c2) * point_y - a * b * point_x - b * c * point_z, 2) + pow((a2 + b2) * point_z - a * c * point_x - b * c * point_y, 2))
		/ (a2 + b2 + c2);

	return distance <= cylinderRadius;
}

std::vector<std::vector<point>> LineDetection::detect(const PointCloud& cloud, float cylinderRadius, float cylinderHeight, int minInliers, float voxelSize) {
    std::vector<std::vector<point>> detectedLines;

    // 除外された点のインデックスを管理するベクトル
    std::vector<bool> excluded_indices(cloud.getSize(), false);

    // ボクセル化された点群のインデックスを格納するベクトル
    std::vector<std::vector<int>> voxelIndices;
    voxelIndices.resize(cloud.getSize());

    // ボクセル化された点群を作成 (ここでは単純な最近傍探索を使用)
    std::vector<point> cloudFiltered;
    for (size_t i = 0; i < cloud.getSize(); ++i) {
        const point& p = cloud.getPoints()[i];
        bool foundVoxel = false;
        for (size_t j = 0; j < cloudFiltered.size(); ++j) {
            const point& voxel = cloudFiltered[j];
            if (std::abs(p.x - voxel.x) < voxelSize / 2 &&
                std::abs(p.y - voxel.y) < voxelSize / 2 &&
                std::abs(p.z - voxel.z) < voxelSize / 2) {
                voxelIndices[j].push_back(i);
                foundVoxel = true;
                break;
            }
        }
        if (!foundVoxel) {
            cloudFiltered.push_back(p);
            voxelIndices.resize(cloudFiltered.size());
            voxelIndices[cloudFiltered.size() - 1].push_back(i);
        }
    }

    for (int voxel_index = 0; voxel_index < (int)cloudFiltered.size(); ++voxel_index) {
        std::vector<int>& point_indices_in_voxel = voxelIndices[voxel_index];

        for (size_t i = 0; i < point_indices_in_voxel.size(); ++i) {
            if (excluded_indices[point_indices_in_voxel[i]]) continue;

            for (size_t j = i + 1; j < point_indices_in_voxel.size(); ++j) {
                if (excluded_indices[point_indices_in_voxel[j]]) continue;

                int index1 = point_indices_in_voxel[i];
                int index2 = point_indices_in_voxel[j];

                const point& point1 = cloud.getPoints()[index1];
                const point& point2 = cloud.getPoints()[index2];
                Track trk = Track(point1, point2);
                if (calcDistance(point1, point2) > 25) continue;
                if (calcDistance(point1, point2) < 1) continue;
                float dx = point2.x - point1.x;
                float dy = point2.y - point1.y;
                float dz = point2.z - point1.z;
                if(dz == 0){
                    continue;
		}
                float tanX = dx / dz;
                float tanY = dy / dz;
                if ((tanX * tanX + tanY * tanY) > 0.04) continue;

                point origin = point1;
                point direction = normalize(subtract(point2, point1));

                std::vector<point> inlier_points;
                std::vector<int> inlier_indices;

                for (size_t k = 0; k < cloud.getSize(); ++k) {
                    if (excluded_indices[k]) continue;

                    const point& current_point = cloud.getPoints()[k];
                    if (isPointInsideCylinder(current_point, origin, direction, cylinderRadius)) {
                        inlier_points.push_back(current_point);
                        inlier_indices.push_back(k);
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
    }

    return detectedLines;
}