#ifndef TRACKING_H
#define TRACKING_H

#include "Track/Track.h"
#include "Cluster/Cluster.h"
#include "AlgorithmList.h"

#include <cmath>
#include <numeric>
#include <algorithm>

#define Proportion_Weight

inline Track linearFit(const std::vector<point>& points) {
    Track output;
    if (points.size() < 2) {
        return output;
    }

    float sumX = 0.0, sumY = 0.0, sumZ = 0.0;
    float sumXZ = 0.0, sumYZ = 0.0, sumZ2 = 0.0;
    size_t n = points.size();

    for (const auto& point : points) {
        float x = point.x;
        float y = point.y;
        float z = point.z;
        sumX += x;
        sumY += y;
        sumZ += z;
        sumXZ += x * z;
        sumYZ += y * z;
        sumZ2 += z * z;
    }

    float tanX, tanY, x0, y0;
    float denom = n * sumZ2 - sumZ * sumZ;

    if (denom == 0) {
        tanX = 0.0f;
        tanY = 0.0f;
        x0 = 0.0f;
        y0 = 0.0f;
    }
    else {
        tanX = (n * sumXZ - sumX * sumZ) / denom;
        tanY = (n * sumYZ - sumY * sumZ) / denom;
        x0 = (sumX - tanX * sumZ) / n;
        y0 = (sumY - tanY * sumZ) / n;
    }

    float z1 = 100;
    float x1 = x0 + tanX * z1;
    float y1 = y0 + tanY * z1;
    point p1 = {0, x0, y0, 0, 0};
    point p2 = {1, x1, y1, z1, 0};

    output.createTrackFromPoints(p1, p2);

    return output;
}

inline Track linearFitFixedPoint(const std::vector<point>& points, const point& fixedPoint) {
    Track output;
    if (points.empty()) {
        return output;
    }

    float x0 = fixedPoint.x;
    float y0 = fixedPoint.y;
    float z0 = fixedPoint.z;

    float sumXZ_prime = 0.0, sumYZ_prime = 0.0, sumZ_prime2 = 0.0;
    float sumZ_prime = 0.0;
    size_t n = points.size();

    for (const auto& point : points) {
        float x = point.x;
        float y = point.y;
        float z = point.z;

        float x_prime = x - x0;
        float y_prime = y - y0;
        float z_prime = z - z0;

        sumXZ_prime += x_prime * z_prime;
        sumYZ_prime += y_prime * z_prime;
        sumZ_prime2 += z_prime * z_prime;
        sumZ_prime += z_prime;
    }

    float tanX, tanY;
    float n_adj = n; //固定点は加味しない
    float denom = n_adj * sumZ_prime2 - sumZ_prime * sumZ_prime;

    if (denom == 0) {
        tanX = 0.0f;
        tanY = 0.0f;
    }
    else {
        tanX = sumXZ_prime / sumZ_prime2;
        tanY = sumYZ_prime / sumZ_prime2;
    }

    point p1 = fixedPoint;

     // 与えられた点群から最大の Z 座標を持つ点を見つける
    auto max_z = std::max_element(points.begin(), points.end(), [](const point& a, const point& b) {
        return a.z < b.z;
    });
    point p2 = *max_z;

    // 最大の Z 座標を持つ点の X, Y 座標を線形近似に基づいて更新
    p2.x = x0 + tanX * (p2.z - z0);
    p2.y = y0 + tanY * (p2.z - z0);

    output.createTrackFromPoints(p1, p2);
    return output;
}

inline bool giveWeight(std::vector<point>& p, float factor, float sandard_depth = 0.0f) {
    //ルールに基づいて重みを計算し、point.valueに格納する
    //計算方法をプリプロセッサで切り替える
    
    //基準点のZ座標から離れるほど重みを小さくする
    // #ifdef Inverse_Proportion_Weight
    // for (int i = 0;i < p.size(); i++){
    //     p[i].value = 1.0f / (1.0f + std::abs(p[i].z - sandard_depth));
    // }
    // #endif

    #ifdef Proportion_Weight
std::cout << "Proportion_Weight is used." << std::endl;
    for (int i = 0;i < p.size(); i++){
        p[i].value = 1.0f - factor * (std::abs(p[i].z - sandard_depth));
        // std::cout << "point[" << i << "] value: " << p[i].value << std::endl;
    }
    #endif

    return true;

}

inline Track linearFit_Weighted(const std::vector<point>& points) {
    Track output;
    if (points.size() < 2) {
        return output;
    }

    float sumX = 0.0, sumY = 0.0, sumZ = 0.0;
    float sumXZ = 0.0, sumYZ = 0.0, sumZ2 = 0.0;
    float sumWeight = 0.0;
    size_t n = points.size();

    for (const auto& point : points) {
        float x = point.x;
        float y = point.y;
        float z = point.z;
        float weight = point.value; // 重みを取得
        sumX += x * weight;
        sumY += y * weight;
        sumZ += z * weight;
        sumXZ += x * z * weight;
        sumYZ += y * z * weight;
        sumZ2 += z * z * weight;
        sumWeight += weight; // 重みの合計を計算
    }   
    float tanX, tanY, x0, y0;
    float denom = sumWeight * sumZ2 - sumZ * sumZ;
    if (denom == 0) {
        tanX = 0.0f;
        tanY = 0.0f;
        x0 = 0.0f;
        y0 = 0.0f;
    }
    else {
        tanX = (sumWeight * sumXZ - sumX * sumZ) / denom;
        tanY = (sumWeight * sumYZ - sumY * sumZ) / denom;
        x0 = (sumX - tanX * sumZ) / sumWeight;
        y0 = (sumY - tanY * sumZ) / sumWeight;
    }
    float z1 = 100;
    float x1 = x0 + tanX * z1;
    float y1 = y0 + tanY * z1;
    point p1 = {0, x0, y0, 0, 0};
    point p2 = {1, x1, y1, z1, 0};
    output.createTrackFromPoints(p1, p2);
        

    return output;
}


inline Track Fit(std::string algorithm, const std::vector<point>& points){
    if(algorithm == FitAlgorithms[0]) {return linearFit(points);}
    else if(algorithm == FitAlgorithms[1]) {return linearFit(points);}
    else if(algorithm == FitAlgorithms[2]) {return linearFit_Weighted(points);}
    else{
        std::cerr << "Algorithm " << algorithm << " is not implemented!!" << std::endl;
        std::cout << "Possible algorithms are..." << std::endl;
        for(const auto &alg : FitAlgorithms){
            std::cout << alg << std::endl;
        }
        Track dummy;
        return dummy;
    }
}

#endif // TRACKING_H