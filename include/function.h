#include <iostream>
#include "utility.h"

// 線形モデル f(p) = (x座標 - x0) * k
struct LinearModel {
    float x0, k;
    float operator()(float x) const {
        return k * std::abs(x - x0);
    }
};

// 二次モデル f(p) = a*x^2 + b*y + c
struct QuadraticModel {
    float a, b, c;
    float operator()(float x) const {
        return a*x*x + b*x + c;
    }
};

// ３次関数モデル f(p) = a*x^3 + b*x^2 + c*x + d
struct CubicModel {
    float a, b, c, d;
    float operator()(float x) const {
        return a*x*x*x + b*x*x + c*x + d;
    }
};
