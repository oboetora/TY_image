// CuFFTWrapper.h
#pragma once

#include "Image/ImageND.h"
#include "Complex3DArray.h"

#include <cufft.h>
#include <cuda_runtime.h>


class CuFFTWrapper {
public:
    // コンストラクタ (ImageND のサイズを受け取る)
    CuFFTWrapper(ImageND* inputImage);

    // デストラクタ
    ~CuFFTWrapper();

    // Forward FFT (GPU メモリを再利用または割り当てる)
    void forwardFFT();

    // Inverse FFT (GPU メモリを再利用または割り当てる)
    void inverseFFT();

    // GPU メモリへのポインタを取得 (const バージョン)
    const cufftComplex* getGpuData() const;

    // GPU メモリへのポインタを取得
    cufftComplex* getGpuData();

    // GPU メモリを指定されたImageへコピー
    void getGpuImageData(ImageND& output);


    // 幅、高さ、深さを取得
    int getWidth() const;
    int getHeight() const;
    int getDepth() const;

private:
    ImageND* m_hostImage;
    int width;
    int height;
    int depth;
    cufftHandle plan;
    float* dev_input = nullptr;
    cufftComplex* dev_output = nullptr;
    bool gpuMemoryAllocated = false;

     // CUDAエラーチェック用のマクロ
    #define CUDA_CHECK(call)                                                        \
    do {                                                                        \
        cudaError_t err = call;                                                 \
        if (err != cudaSuccess) {                                               \
            std::cerr << "CUDA Error at " << __FILE__ << ":" << __LINE__        \
                      << " - " << cudaGetErrorString(err) << std::endl;       \
            throw std::runtime_error("CUDA error");                              \
        }                                                                       \
    } while (0)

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

    // GPU メモリを割り当てる
    void allocateGpuMemory();

    // GPU メモリを解放する
    void freeGpuMemory();
};