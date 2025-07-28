#include "Track/Track.h"
#include <cmath>

Track::Track() : point1({0, 0.0f, 0.0f, 0.0f, 0.0f}), point2({0, 0.0f, 0.0f, 0.0f, 0.0f}), tx(0.0f), ty(0.0f) {}

Track::Track(point p1, point p2) : point1(p1), point2(p2) {
    calculateAngles();
}

Track::Track(point p1, float tx, float ty) : point1(p1), point2({0, 0.0f, 0.0f, 0.0f, 0.0f}), tx(tx), ty(ty) {
    point2.z = p1.z + 100.0;
    point2.x = p1.x + tx * 100.0; // 仮の値
    point2.y = p1.y + ty * 100.0; // 仮
    point2.value = 0.0f; // value はここでは意味を持たない    
}

void Track::createTrackFromPoints(point p1, point p2) {
    point1 = p1;
    point2 = p2;
    calculateAngles();
}

point Track::getPointOnTrackByZ(float z) const {
    point p;

    // Z 座標から X 座標と Y 座標を計算
    float dx = tx * (z - point1.z);
    float dy = ty * (z - point1.z);

    p.x = point1.x + dx;
    p.y = point1.y + dy;
    p.z = z;
    p.value = 0.0f; // value はここでは意味を持たない
    return p;
}

float Track::distance(const point& p) const {
    // https://mathworld.wolfram.com/Point-LineDistance3-Dimensional.html
    float x0 = p.x, y0 = p.y, z0 = p.z;
    float x1 = point1.x, y1 = point1.y, z1 = point1.z;
    float x2 = point2.x, y2 = point2.y, z2 = point2.z;

    float numerator = sqrt(
        pow((y2 - y1) * (z0 - z1) - (z2 - z1) * (y0 - y1), 2) +
        pow((z2 - z1) * (x0 - x1) - (x2 - x1) * (z0 - z1), 2) +
        pow((x2 - x1) * (y0 - y1) - (y2 - y1) * (x0 - x1), 2)
    );

    float denominator = sqrt(pow(x2 - x1, 2) + pow(y2 - y1, 2) + pow(z2 - z1, 2));

    if (denominator == 0) {
        return std::numeric_limits<float>::max(); // または適切なエラー処理
    }

    return numerator / denominator;
}

void Track::calculateAngles() {
    float dx = point2.x - point1.x;
    float dy = point2.y - point1.y;
    float dz = point2.z - point1.z;
    if (dz == 0) {
        tx = 0;
        ty = 0;
    } else {
    tx = dx / dz; // X 軸方向の角度 
    ty = dy / dz; // Y 軸方向の角度
    }
}