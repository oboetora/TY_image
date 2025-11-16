// include/FFT/CuFFTWrapper.h
#pragma once

#include "Image/CUImageND.h"
#include <cufft.h>

// cuFFTエラーチェック用のマクロ
#define CUFFT_CHECK(call)                                                       \
do {                                                                        \
    cufftResult err = call;                                                \
    if (err != CUFFT_SUCCESS) {                                             \
        std::cerr << "cuFFT Error at " << __FILE__ << ":" << __LINE__       \
                    << " - " << err << std::endl;                              \
        throw std::runtime_error("cuFFT error");                             \
    }                                                                       \
} while (0)

class CuFFTWrapper {
public:
    // コンストラクタ (CUImageND オブジェクトを受け取る)
    CuFFTWrapper(int width, int height, int depth);

    // デストラクタ
    ~CuFFTWrapper();

    // Forward FFT (GPU メモリに対して動作)
    void forwardFFT(CUImageND& image, CUImageND& output);

    // Inverse FFT (GPU メモリに対して動作)
    void inverseFFT(CUImageND& compImage, CUImageND& output);

    
private:
    cufftHandle plan;
    cufftHandle inverseplan;
    int m_width;
    int m_height;
    int m_depth;
};