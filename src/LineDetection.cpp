#include "Track/Track.h"
#include "PointCloud/PointCloud.h"
#include "LineDetection/LineDetection.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <functional>
#include <unordered_map>
#include <string>

#include "AlgorithmList.h"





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

bool isPointInsideCylinder(const point& current_point, const point& origin, const point& direction, float cylinderRadius) {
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

std::vector<Line> LineDetection(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc
) {
    std::vector<Line> detectedLines;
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
            std::vector< point> inlier_points;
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

//基本はLineDetectionと同じ。一つの点に対し、最も多くの点を含む直線を検出する
std::vector<Line> LineDetection_ranking(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight, // 無視される
    int minInliers,
    float voxelSize,      // 無視される（必要なら later で）
    LineCandidateCut cutFunc
) {
    std::vector<Line> detectedLines;
    std::vector<bool> excluded_indices(cloud.getSize(), false);

    const auto& points = cloud.getPoints();
    const size_t N = points.size();

    for (size_t i = 0; i < N; ++i) {
        if (excluded_indices[i]) continue;

        int best_index = -1;
        int max_inliers = 0;
        std::vector<int> best_inlier_indices;

        for (size_t j = i + 1; j < N; ++j) {
            if (excluded_indices[j]) continue;

            const point& p1 = points[i];
            const point& p2 = points[j];

            if (cutFunc && !cutFunc(p1, p2)) continue;

            point origin = p1;
            point direction = normalize(subtract(p2, p1));

            std::vector<int> inlier_indices;
            for (size_t k = 0; k < N; ++k) {
                if (excluded_indices[k]) continue;
                if (isPointInsideCylinder(points[k], origin, direction, cylinderRadius)) {
                    inlier_indices.push_back(static_cast<int>(k));
                }
            }

            if (inlier_indices.size() >= static_cast<size_t>(minInliers) &&
                inlier_indices.size() > static_cast<size_t>(max_inliers)) {
                max_inliers = static_cast<int>(inlier_indices.size());
                best_index = static_cast<int>(j);
                best_inlier_indices = std::move(inlier_indices);
            }
        }

        if (best_index != -1) {
            std::vector<point> inlier_points;
            inlier_points.reserve(best_inlier_indices.size());
            for (int idx : best_inlier_indices) {
                inlier_points.push_back(points[idx]);
                excluded_indices[idx] = true;
            }
            detectedLines.push_back(std::move(inlier_points));
        }
    }

    return detectedLines;
}


std::unordered_map<std::string, std::vector<int>> createGrid(const PointCloud& cloud, float gridSize) {
    std::unordered_map<std::string, std::vector<int>> grid;

    for (size_t i = 0; i < cloud.getSize(); ++i) {
        const point& p = cloud.getPoints()[i];

        // グリッド座標を計算
        int x = static_cast<int>(std::floor(p.x / gridSize));
        int y = static_cast<int>(std::floor(p.y / gridSize));
        int z = static_cast<int>(std::floor(p.z / gridSize));

        // キーを生成
        std::string key = std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(z);

        // グリッドに点の ID を追加
        grid[key].push_back(static_cast<int>(i));
    }

    return grid;
}

std::vector<point> getInliersWithGrid(const Track& line, const PointCloud& cloud, float cylinderRadius, const std::unordered_map<std::string, std::vector<int>>& grid, float gridSize) {
    std::vector<point> inliers;

    // 直線に近いグリッドセルを特定
    int x0 = static_cast<int>(std::floor(line.getPoint1().x / gridSize));
    int y0 = static_cast<int>(std::floor(line.getPoint1().y / gridSize));
    int z0 = static_cast<int>(std::floor(line.getPoint1().z / gridSize));
    int x1 = static_cast<int>(std::floor(line.getPoint2().x / gridSize));
    int y1 = static_cast<int>(std::floor(line.getPoint2().y / gridSize));
    int z1 = static_cast<int>(std::floor(line.getPoint2().z / gridSize));

    // 近傍のグリッドセルを探索 (簡単な例として、中心のセルのみを探索)
    for (int x = std::min(x0, x1) - 1; x <= std::max(x0, x1) + 1; ++x) {
        for (int y = std::min(y0, y1) - 1; y <= std::max(y0, y1) + 1; ++y) {
            for (int z = std::min(z0, z1) - 1; z <= std::max(z0, z1) + 1; ++z) {
                std::string key = std::to_string(x) + "," + std::to_string(y) + "," + std::to_string(z);

                // グリッドセルが存在する場合
                if (grid.count(key) > 0) {
                    // グリッドセルに含まれる点の ID を取得
                    const std::vector<int>& pointIds = grid.at(key);

                    // 各点について、円柱内にあるかどうかを判定
                    for (int pointId : pointIds) {
                        const point& current_point = cloud.getPoints()[pointId];
                        if (isPointInsideCylinder(current_point, line.getPoint1(), normalize(subtract(line.getPoint2(), line.getPoint1())), cylinderRadius)) {
                            inliers.push_back(current_point);
                        }
                    }
                }
            }
        }
    }

    return inliers;
}


std::vector<Line> LineDetection_hash(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc
) {
    std::vector<Line> detectedLines;
    std::vector<bool> excluded_indices(cloud.getSize(), false);

    std::vector<int> all_indices(cloud.getSize());
    for (size_t i = 0; i < cloud.getSize(); ++i) {
        all_indices[i] = static_cast<int>(i);
    }

    //  力の限り並列化
#pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < all_indices.size(); ++i) {
        if (excluded_indices[all_indices[i]]) continue;
        for (size_t j = i + 1; j < all_indices.size(); ++j) {
            if (excluded_indices[all_indices[j]]) continue;

            int index1 = all_indices[i];
            int index2 = all_indices[j];
            const point& point1 = cloud.getPoints()[index1];
            const point& point2 = cloud.getPoints()[index2];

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
#pragma omp critical
                {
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



std::vector<Line> LineDetection(
    std::string algorithm,
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc
){
    
    if(algorithm == LineDetectionAlgorithms[0]){
        return LineDetection(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc);
    }else if(algorithm == LineDetectionAlgorithms[1]){
        return LineDetection_ranking(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc);
    }else if(algorithm == LineDetectionAlgorithms[2]){
        return LineDetection_hash(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc);
    }else{
        std::cerr << "Algorithm " << algorithm << " is not implemented!! Default algorithm (cylinder) will be selected" << std::endl;
        std::cout << "Possible algorithms are..." << std::endl;
        for(const auto &alg : LineDetectionAlgorithms){
            std::cout << alg << std::endl;
        }
        return LineDetection(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc);
    }
}