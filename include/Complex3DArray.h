// Complex3DArray.h
// 複素数の3次元配列 (テンプレート, ヘッダオンリー)
// 使い方: #include "NR3/Complex3DArray.h"

#pragma once

#include <vector>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <cassert>
#include <algorithm>
#include <numeric>
#include <functional>


template <typename T = double>
class Complex3DArray {
public:
    using value_type = T;
    using complex_type = std::complex<T>;

    Complex3DArray() noexcept : nx_(0), ny_(0), nz_(0) {}

    // コンストラクタ: サイズを指定して初期化（オプションで初期値）
    Complex3DArray(std::size_t nx, std::size_t ny, std::size_t nz, const complex_type& init = complex_type{})
        : nx_(nx), ny_(ny), nz_(nz), data_(nx * ny * nz, init) {}

    // 次元取得
    std::size_t nx() const noexcept { return nx_; }
    std::size_t ny() const noexcept { return ny_; }
    std::size_t nz() const noexcept { return nz_; }

    // 総要素数
    std::size_t size() const noexcept { return data_.size(); }

    // リサイズ（既存データはクリアされる）
    void resize(std::size_t nx, std::size_t ny, std::size_t nz, const complex_type& init = complex_type{}) {
        nx_ = nx; ny_ = ny; nz_ = nz;
        data_.assign(nx * ny * nz, init);
    }

    // 添え字計算 (i: x, j: y, k: z). 格納順は x 最速 (row-major with x inner-most)
    inline std::size_t index(std::size_t i, std::size_t j, std::size_t k) const noexcept {
        return (k * ny_ + j) * nx_ + i;
    }

    // 境界チェックありアクセス
    complex_type& at(std::size_t i, std::size_t j, std::size_t k) {
        if (i >= nx_ || j >= ny_ || k >= nz_) throw std::out_of_range("Complex3DArray::at index out of range");
        return data_[index(i,j,k)];
    }
    const complex_type& at(std::size_t i, std::size_t j, std::size_t k) const {
        if (i >= nx_ || j >= ny_ || k >= nz_) throw std::out_of_range("Complex3DArray::at index out of range");
        return data_[index(i,j,k)];
    }

    // 速いアクセス (デバッグ時は assert で検査)
    complex_type& operator()(std::size_t i, std::size_t j, std::size_t k) {
        assert(i < nx_ && j < ny_ && k < nz_);
        return data_[index(i,j,k)];
    }
    const complex_type& operator()(std::size_t i, std::size_t j, std::size_t k) const {
        assert(i < nx_ && j < ny_ && k < nz_);
        return data_[index(i,j,k)];
    }

    // 生データアクセス
    complex_type* data() noexcept { return data_.empty() ? nullptr : data_.data(); }
    const complex_type* data() const noexcept { return data_.empty() ? nullptr : data_.data(); }

    // すべての要素を同じ値で埋める
    void fill(const complex_type& v) { std::fill(data_.begin(), data_.end(), v); }

    // 要素ごとの演算 (this を更新)
    void add_inplace(const Complex3DArray& other) {
        if (nx_ != other.nx_ || ny_ != other.ny_ || nz_ != other.nz_) throw std::invalid_argument("size mismatch");
        for (std::size_t i = 0; i < data_.size(); ++i) data_[i] += other.data_[i];
    }
    void sub_inplace(const Complex3DArray& other) {
        if (nx_ != other.nx_ || ny_ != other.ny_ || nz_ != other.nz_) throw std::invalid_argument("size mismatch");
        for (std::size_t i = 0; i < data_.size(); ++i) data_[i] -= other.data_[i];
    }
    void mul_inplace(const complex_type& s) {
        for (auto &v : data_) v *= s;
    }

    // 要素ごとの積を新しい配列で返す
    Complex3DArray elem_mul(const Complex3DArray& other) const {
        if (nx_ != other.nx_ || ny_ != other.ny_ || nz_ != other.nz_) throw std::invalid_argument("size mismatch");
        Complex3DArray out(nx_, ny_, nz_);
        for (std::size_t i = 0; i < data_.size(); ++i) out.data_[i] = data_[i] * other.data_[i];
        return out;
    }

    // 共役を取った新しい配列を返す
    Complex3DArray conj() const {
        Complex3DArray out(nx_, ny_, nz_);
        for (std::size_t i = 0; i < data_.size(); ++i) out.data_[i] = std::conj(data_[i]);
        return out;
    }

    // ノルム二乗 (全要素の abs^2 の合計)
    T norm2() const noexcept {
        T acc{};
        for (const auto &v : data_) acc += std::norm(v);
        return acc;
    }

    // 全要素に対するユーザー関数適用 (ラムダ: void(std::size_t idx, complex_type& v))
    template <typename Fn>
    void for_each_index(Fn&& fn) {
        for (std::size_t idx = 0; idx < data_.size(); ++idx) fn(idx, data_[idx]);
    }

    // イテレータ
    auto begin() noexcept { return data_.begin(); }
    auto end() noexcept { return data_.end(); }
    auto begin() const noexcept { return data_.begin(); }
    auto end() const noexcept { return data_.end(); }

    // 比較 (完全一致)
    bool operator==(const Complex3DArray& o) const noexcept { return nx_ == o.nx_ && ny_ == o.ny_ && nz_ == o.nz_ && data_ == o.data_; }
    bool operator!=(const Complex3DArray& o) const noexcept { return !(*this == o); }

private:
    std::size_t nx_, ny_, nz_;
    std::vector<complex_type> data_;
};

