#include "Deconvolution/Deconvolution.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

Convolve::Convolve() {}

Convolve::~Convolve() {
    delete[] m_kerneldata;
}

void Convolve::setKernel(const float* kerneldata, int kernelwidth, int kernelheight, int kerneldepth) {
    // 既存カーネルを解放
    delete[] m_kerneldata;
    m_kerneldata = nullptr;

    m_kernelwidth  = kernelwidth;
    m_kernelheight = kernelheight;
    m_kerneldepth  = kerneldepth;

    size_t size = static_cast<size_t>(kernelwidth) * kernelheight * kerneldepth;
    m_kerneldata = new float[size];

    std::copy(kerneldata, kerneldata + size, m_kerneldata);
}

const float* Convolve::getKernel() const {
    return m_kerneldata;
}

// リフレクト境界処理を行うヘルパー関数
int reflect(int index, int max_index) {
    if (index < 0) {
        return -index;
    }
    if (index >= max_index) {
        return 2 * max_index - index - 1;
    }
    return index;
}

void Convolve::apply(ImageND &input) {
    if (!m_kerneldata) {
        throw std::runtime_error("Kernel is not set.");
    }

    int w = input.width;
    int h = input.height;
    int d = input.depth;

    // 出力バッファ
    std::vector<float> output(w * h * d, 0.0f);

    int kw = m_kernelwidth;
    int kh = m_kernelheight;
    int kd = m_kerneldepth;

    int kx_center = kw / 2;
    int ky_center = kh / 2;
    int kz_center = kd / 2;

    for (int z = 0; z < d; ++z) {
        for (int y = 0; y < h; ++y) {
            for (int x = 0; x < w; ++x) {
                double sum = 0.0;

                for (int kz = 0; kz < kd; ++kz) {
                    // リフレクト境界処理を適用
                    int iz = reflect(z + (kz - kz_center), d);

                    for (int ky = 0; ky < kh; ++ky) {
                        // リフレクト境界処理を適用
                        int iy = reflect(y + (ky - ky_center), h);

                        for (int kx = 0; kx < kw; ++kx) {
                            // リフレクト境界処理を適用
                            int ix = reflect(x + (kx - kx_center), w);

                            float pixel = input.at(ix, iy, iz);
                            float weight = m_kerneldata[(kz * kh + ky) * kw + kx];
                            sum += pixel * weight;
                        }
                    }
                }

                output[(z * h + y) * w + x] = static_cast<float>(sum);
            }
        }
    }

    // 計算結果を input に書き戻し
    std::copy(output.begin(), output.end(), input.data);
}