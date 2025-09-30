#ifndef LINE_DETECTION_H
#define LINE_DETECTION_H

#include "Track/Track.h"
#include "PointCloud/PointCloud.h"
#include <vector>
#include <cmath>
#include <algorithm>
#include <functional>
#include <unordered_map>
#include <string>
#include <iostream>

#include "AlgorithmList.h"

using LineCandidateCut = std::function<bool(const point&, const point&)>;
using Line = std::vector<point>;

float calcDistance(const point& p1, const point& p2);
point subtract(const point& p1, const point& p2);
point normalize(const point& p);
bool isPointInsideCylinder(const point& current_point, const point& origin, const point& direction, float cylinderRadius);

std::vector<Line> LineDetection(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc = nullptr
);

std::vector<Line> LineDetection_ranking(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc = nullptr
);

std::unordered_map<std::string, std::vector<int>> createGrid(const PointCloud& cloud, float gridSize);

std::vector<point> getInliersWithGrid(
    const Track& line,
    const PointCloud& cloud,
    float cylinderRadius,
    const std::unordered_map<std::string, std::vector<int>>& grid,
    float gridSize
);

std::vector<Line> LineDetection_hash(
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc = nullptr
);

std::vector<Line> LineDetection_cluster(
    const PointCloud& cloud,
    int minInliers,
    LineCandidateCut cutFunc = nullptr
);

std::vector<Line> LineDetection_chain(
    const PointCloud& cloud,
    float sphereRadius,
    int minInliers,
    float angleThreshold = M_PI/4.0f,
    LineCandidateCut cutFunc = nullptr
);

std::vector<Line> LineDetection_candidatelist(
    const PointCloud& cloud,
    const PointCloud& candidate_cloud,
    float cylinderRadius,
    float cylinderHeight, // 無視される
    int minInliers,
    float voxelSize,      // 無視される（必要なら later で）
    LineCandidateCut cutFunc = nullptr
);

std::vector<Line> LineDetection(
    std::string algorithm,
    const PointCloud& cloud,
    float cylinderRadius,
    float cylinderHeight,
    int minInliers,
    float voxelSize,
    LineCandidateCut cutFunc = nullptr
);

#endif // LINE_DETECTION_H
