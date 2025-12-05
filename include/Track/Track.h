
#ifndef TRACK_H
#define TRACK_H

#include "Cluster/Cluster.h"


#include <vector>
#include <numeric>  // std::accumulate
#include <limits>   // std::numeric_limits
#include <algorithm> // std::minmax_element
#include <cmath>   // atan2

class Track {
public:
    Track();
    Track(point p1, point p2);
    Track(const Track&) = default;
    Track& operator=(const Track&) = default;
    Track(point p1, float tx, float ty);
    ~Track() = default;

    // 2点を結ぶ直線を作成する
    void createTrackFromPoints(point p1, point p2);

    // Z 座標に対応する直線上の点を計算する
    point getPointOnTrackByZ(float z) const;

    // 点と直線との距離を計算する
    float distance(const point& p) const;

    // メンバ変数のゲッター
    point getPoint1() const { return point1; }
    point getPoint2() const { return point2; }
    float getTx() const { return tx; }
    float getTy() const { return ty; }
    

private:
    point point1; // 直線上の点 1
    point point2; // 直線上の点 2
    float tx;      // Z 軸に対する X 軸方向の角度(tangent)
    float ty;      // Z 軸に対する Y 軸方向の角度(tangent)
    
    // 角度を計算するヘルパー関数
    void calculateAngles();
};

#endif //TRACK_H