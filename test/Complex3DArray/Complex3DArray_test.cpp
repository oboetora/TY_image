#include <iostream>
#include <cassert>
#include <complex>
#include "NR3/Complex3DArray.h"

int main() {
    using namespace NR3;
    using C = Complex3DArray<double>;

    const std::size_t nx = 4, ny = 3, nz = 2;
    C a(nx, ny, nz, std::complex<double>{1.0, 2.0});
    const std::size_t total = nx * ny * nz;
    assert(a.size() == total);

    // 初期ノルム
    double expected_each = std::norm(std::complex<double>{1.0,2.0}); // 1^2 + 2^2 = 5
    double expected_total = expected_each * total; // 5 * 24 = 120
    double n2 = a.norm2();
    assert(n2 == expected_total);

    // 一要素を変更
    a(1,0,0) = std::complex<double>{3.0,4.0}; // abs^2 = 25
    expected_total = expected_each * (total - 1) + std::norm(std::complex<double>{3.0,4.0}); // 23*5 + 25 = 140
    n2 = a.norm2();
    assert(n2 == expected_total);

    // 共役
    auto b = a.conj();
    assert(b(1,0,0) == std::conj(a(1,0,0)));

    // elem_mul: a * b (where b is conj) gives real non-negative values
    auto c = a.elem_mul(b);
    // check one element: a * conj(a) == abs^2
    auto val = c(1,0,0);
    assert(std::abs(val.real() - std::norm(a(1,0,0))) < 1e-12);

    std::cout << "Complex3DArray test passed\n";
    return 0;
}
