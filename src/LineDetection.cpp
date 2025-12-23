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
                detectedLines.push_back(inlier_points);
                for (int inlier_index : inlier_indices) {
                    excluded_indices[inlier_index] = true;
                }
            }
        }
    }
    return detectedLines;
}

std::vector<Line> LineDetection_cluster(
    const PointCloud& cloud,
    int minInliers,
    LineCandidateCut cutFunc
){
    std::vector<Line> detectedLines;

    const auto& points = cloud.getPoints();
    std::unordered_map<int, Line> clusters;

    // クラスターIDごとに分類
    for (const auto& pt : points) {
        clusters[pt.id].push_back(pt);
    }

    for (auto& [clusterID, line] : clusters) {
        if ((int)line.size() >= minInliers) {
            detectedLines.push_back(line);
        }
    }

    return detectedLines;
}


std::vector<Line> LineDetection_chain(
    const PointCloud& cloud,
    float sphereRadius,
    int minInliers,
    float angleThreshold, // 角度の閾値、とりあえずデフォルト45度
    LineCandidateCut cutFunc
) {
    std::vector<Line> detectedLines;
    std::vector<bool> excluded_indices(cloud.getSize(), false);
    const auto& points = cloud.getPoints();
    const size_t N = points.size();

    for (size_t i = 0; i < N; ++i) {
        if (excluded_indices[i]) continue;

        Line current_line_points; // Line型に変更
        std::vector<int> current_line_indices;
        current_line_points.push_back(points[i]);//基準となる１点をまず追加
        current_line_indices.push_back(static_cast<int>(i));
        excluded_indices[i] = true;

        int current_point_index = i;

        while (true) {
            int nearest_neighbor_index = -1;//基準点の最近傍となる点のインデックス
            float min_distance = std::numeric_limits<float>::max();

            for (size_t j = 0; j < N; ++j) {
                if (excluded_indices[j]) continue;//追加済みならスキップ

                float dist = calcDistance(points[current_point_index], points[j]);//基準点と探索対称点の距離を計算
                if(current_line_points.size() < 3){
                    if (dist <= sphereRadius && dist < min_distance) {
                        min_distance = dist;
                        nearest_neighbor_index = static_cast<int>(j);
                    }
                }else{
                    point p0 = current_line_points[current_line_points.size() - 2];
                    point p1 = points[current_point_index];//=current_line_points[current_line_points.size()-1]
                    point p2 = points[j];
                    point direction1 = Psub(p0, p1);
                    point direction2 = Psub(p1, p2);
                    float angle = Pangle(direction1, direction2);
                    if(dist <= sphereRadius && dist < min_distance && angle <= angleThreshold){
                        min_distance = dist;
                        nearest_neighbor_index = static_cast<int>(j);
                    }
                }
                
            }

            if (nearest_neighbor_index == -1) {
                // 近傍点が見つからなかった
                break;
            }

            current_line_points.push_back(points[nearest_neighbor_index]);
            current_line_indices.push_back(nearest_neighbor_index);
            excluded_indices[nearest_neighbor_index] = true;
            current_point_index = nearest_neighbor_index;

        }

        if (current_line_points.size() >= static_cast<size_t>(minInliers)) {
            detectedLines.push_back(current_line_points);
        } else {
            // 短い線分は除外。除外された点のフラグを戻す。
            for (int idx : current_line_indices) {
                excluded_indices[idx] = false;
            }
        }

    }

    return detectedLines;
}

//ベーシックにはLineDetection_rankingと同じである。ただし、ransac的な候補となる点群を別に与える
std::vector<Line> LineDetection_candidatelist(
    const PointCloud& cloud,
    const PointCloud& candidate_cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc
){
    std::vector<Line> detectedLines;
    
    const auto& points = cloud.getPoints();
    const auto& candidate_points = candidate_cloud.getPoints();
    const size_t N = points.size();
    const size_t Nc = candidate_points.size();
    
    // 除外フラグ（現状ロジックでは更新されていないため、読み取り専用として扱います）
    // もし貪欲法的に更新する場合は並列化のアプローチが変わりますが、今回はコメントアウトされている前提で進めます。
    std::vector<bool> excluded_indices(Nc, false);

    // detectedLinesへの書き込み競合を防ぐため、スレッドごとに一時保存するか、Criticalセクションを使います。
    // ここではCriticalを使いますが、ロック時間を減らす工夫をしています。
    
    // 外側のループを並列化
    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < Nc; ++i) {
        if (excluded_indices[i]) continue;

        int best_j = -1;
        int max_inliers = 0;

        const point& p1 = candidate_points[i];

        // --- 探索フェーズ ---
        for (size_t j = i + 1; j < Nc; ++j) {
            if (excluded_indices[j]) continue;

            const point& p2 = candidate_points[j];
            if (cutFunc && !cutFunc(p1, p2)) continue;

            // ベクトル計算の正規化などをここで行う
            point direction = subtract(p2, p1);
            // ※ここでnormalizeのコストがかかる場合、簡易チェックを入れると良い
            direction = normalize(direction);

            // 【重要】ここで vector を作らず、カウントだけ行う
            int current_inliers = 0;
            
            // SIMD化のヒント（コンパイラによる自動ベクトル化を期待）
            for (size_t k = 0; k < N; ++k) {
                if (isPointInsideCylinder(points[k], p1, direction, cylinderRadius)) {
                    current_inliers++;
                }
            }

            if (current_inliers >= minInliers && current_inliers > max_inliers) {
                max_inliers = current_inliers;
                best_j = static_cast<int>(j);
            }
        }

        // --- 構築フェーズ ---
        // ベストな相手が見つかった場合のみ、高価な vector 構築を行う
        if (best_j != -1) {
            const point& p2 = candidate_points[best_j];
            point direction = normalize(subtract(p2, p1));
            
            std::vector<point> inlier_points;
            inlier_points.reserve(max_inliers); // メモリ確保を一回に抑える

            // 再度ループを回して点を回収する（計算コストよりメモリアロケーション回避を優先）
            for (size_t k = 0; k < N; ++k) {
                if (isPointInsideCylinder(points[k], p1, direction, cylinderRadius)) {
                    inlier_points.push_back(points[k]);
                }
            }

            // 結果リストへの追加は排他制御が必要
            #pragma omp critical
            {
                detectedLines.push_back(std::move(inlier_points));
                // excluded_indices[best_j] = true; // 元コードでコメントアウトされていた部分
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
    }else if(algorithm == LineDetectionAlgorithms[3]){
        return LineDetection_cluster(cloud, minInliers, cutFunc);
    }else if(algorithm == LineDetectionAlgorithms[4]){
        return LineDetection_chain(cloud, cylinderRadius, minInliers, M_PI/4.0f, cutFunc);
    }else{
        std::cerr << "Algorithm " << algorithm << " is not implemented!! Default algorithm (cylinder) will be selected" << std::endl;
        std::cout << "Possible algorithms are..." << std::endl;
        for(const auto &alg : LineDetectionAlgorithms){
            std::cout << alg << std::endl;
        }
        return LineDetection(cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc);
    }
}