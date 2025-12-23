#pragma once

#include "Image/ImageND.h"
#include "utility.h"
#include <cuda_runtime.h>
#include <cufft.h>

#define NOMINMAX
#define byte win_byte // windows.h の後で定義

#include <windows.h>
#include <psapi.h>
#include <iostream>

#define _CRTDBG_MAP_ALLOC
#include <cstdlib>
#include <crtdbg.h>
#undef byte

// CUDAエラーチェック用のマクロ
#define CUDA_CHECK(call)                                                        \
do {                                                                        \
    cudaError_t err = call;                                                 \
    if (err != cudaSuccess) {                                               \
        std::cerr << "CUDA Error at " << __FILE__ << ":" << __LINE__       \
                    << " - " << cudaGetErrorString(err) << std::endl;      \
        throw std::runtime_error("CUDA error");                             \
    }                                                                       \
} while (0)

typedef cufftComplex ComplexF;

// void printMemoryUsage();
class CUImageND {
public:
    // コンストラクタ (ImageND オブジェクトへの参照を受け取る)
    CUImageND(ImageND* image);

    //コンストラクタ（計算結果の出力などのための初期化）
    CUImageND(int width, int height, int depth, bool isComplex = false);

    // デストラクタ
    ~CUImageND();

    // GPU メモリへのポインタを取得
    float* getGpuData() const;

    // GPU メモリへのポインタを取得 (複素数)
    ComplexF* getGpuComplexData() const;

    // ImageND オブジェクトへの参照を取得
    const ImageND* getImageND() const;

    // GPU メモリから ImageND オブジェクトにデータをコピー
    void copyToHost(ImageND* image) const;

    void copyToHostComplex(ComplexF* fftimage) const;

    void copyToDevice(ImageND* image) const;

    void scale(float factor);

    voxel max_voxel();

    void normalize();

    void backgroundclip(float percent);

    int getW() const { return m_width; };
    int getH() const { return m_height; };
    int getD() const { return m_depth; };

    bool isGpuComplex() const{return m_isComplex;};

private:
    ImageND* imageND = nullptr; // ImageND オブジェクトへの参照
    float* m_dev_data = 0;  // GPU メモリへのポインタ (実数データ)
    ComplexF* m_dev_complexdata = 0;
    bool m_isComplex = false;
    bool m_ownsData = false; //CUImageNDがGPUメモリを破棄するかどうかを示す

    int m_width = 0;
    int m_height = 0;
    int m_depth = 0;

    // GPU メモリを割り当てる
    void allocateGpuMemory();

    // GPU メモリを解放する
    void freeGpuMemory();

    // CUDA の可用性を確認
    bool isCudaAvailable() const;

    // CUDA デバイスを初期化
    bool initializeCuda() const;

};

bool initializeCUDA();