#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Image/CUImageND.h"
#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"
#include "utility.h"

#include "NR3/NRMatrix.h"
#include "NR3/convolution.h"

#include "FFT/CuFFTWrapper.h"
#include "FFT/CudaConvolutionManipulator.h"
#include <cmath>
#include <iostream>
#include <random>  // ガウス分布のために追加
#include <cuda_runtime.h>
#include <cufft.h>

#define M_PI 3.14159265

TEST_CASE("CUImageND and CuFFTWrapper Combination", "[CuFFTWrapper]") {
    int width = 8;
    int height = 8;
    int depth = 4;
    
    //ホスト側でテストデータを準備
    ImageND inputImage(width, height, depth);
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                inputImage.at(x, y, z) = sin(2.0 * M_PI * x / width) + cos(2.0 * M_PI * y / height) + sin(2.0 * M_PI * z / depth);
            }
        }
    }
    ImageND copiedinputImage = inputImage;
    

    // GPU にデータを転送
    CUImageND cuImage(&inputImage);

    //FFTの結果を格納するメモリを確保
    CUImageND cuImage_fft(width,height,depth/2+1,true);
    std::cout << sizeof(float) << " : " << sizeof(ComplexF) << std::endl;
    //アウトプットを格納するメモリの確保
    
    
    // CuFFTWrapper のインスタンスを作成
    CuFFTWrapper fft;
    

    // Forward FFT を実行
    fft.forwardFFT(cuImage, cuImage_fft);
    
    ComplexF* fftdata_host = (ComplexF*)malloc(sizeof(ComplexF) * width*height*(depth/2+1));;
    cuImage_fft.copyToHostComplex(fftdata_host);
    std::cout << fftdata_host  << std::endl;
    // std::cout << __LINE__ << std::endl;

    // 結果をホストメモリにコピー
    ImageND outputImage(width, height, depth);
    CUImageND cuImage_output(&outputImage);

    

    // Inverse FFT を実行
    fft.inverseFFT(cuImage_fft, cuImage_output);
    

    

    cuImage_output.scale(1.0f/(width*height*depth));
    cuImage_output.copyToHost(&outputImage);
    
    

    // テストデータと処理結果を比較
    float tolerance = 0.01f;  // 許容誤差
    bool success = true;
    for (int z = 0; z < depth; ++z) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                std::cout << outputImage.at(x, y, z) << " : " << copiedinputImage.at(x,y,z) << std::endl;
                int index = x + width*y + width*height*z;
                // std::cout << fftdata_host[index].x << " + " << fftdata_host[index].y << "i" << std::endl;
                if(!(outputImage.at(x, y, z) == Approx(copiedinputImage.at(x, y, z)).epsilon(tolerance))){
                    success = false;
                }
            }
        }
    }
    

    if(success){
         std::cout << "test success" << std::endl;
    }
}


// ガウス関数
float gaussian(int x, int y, int z, float centerX, float centerY, float centerZ, float sigma) {
    float dx = x - centerX;
    float dy = y - centerY;
    float dz = z - centerZ;
    return exp(-(dx * dx + dy * dy + dz * dz) / (2 * sigma * sigma)); 
}

TEST_CASE("CudaConvolutionManipulator Gaussian Deconvolution Test", "[CudaConvolutionManipulator]") {
    // テストに使用する画像のサイズ
    const int width = 120;
    const int height = 100;
    const int depth = 100;

    // ガウス関数のパラメータ
    float centerX = width / 2.0f;
    float centerY = height / 2.0f;
    float centerZ = depth / 2.0f;
    float kernelSigma = 10.0f;  // カーネルのシグマ値
    float inputSigma = 15.0f;   // 入力画像のシグマ値 (カーネルより大きく)

    // 1. カーネル画像の生成 (ガウシアン)
    ImageND kernelImage(width, height, depth);
    float kernelSum = 0.0f;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                kernelImage.at(x, y, z) = gaussian(x, y, z, centerX, centerY, centerZ, kernelSigma);
                kernelSum += kernelImage.at(x, y, z);
            }
        }
    }
    CUImageND cuKernel(&kernelImage);

    shift(kernelImage, width/2, height/2, depth/2);
    // 正規化
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                kernelImage.at(x, y, z) /= kernelSum;
            }
        }
    }
    std::cout << "kernel created" << std::endl;

     // 2. ノイズ画像の生成 (フラットな0)
    std::mt19937 rng(42); // 固定シードで再現性あり
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);

    ImageND noisePatternImage(width, height, depth);
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                noisePatternImage.at(x, y, z) = dist(rng); // 0〜1のランダム値
            }
        }
    }
    std::cout << "noise created" << std::endl;

    // 3. CUImageND オブジェクトを作成
    std::optional<ImageND> noise = noisePatternImage; // optionalの初期化を修正

    // 4. CudaConvolutionManipulator オブジェクトを作成
    CudaConvolutionManipulator manipulator(kernelImage, noise); // noise を渡す

    // 5. CUImageND オブジェクトを2つ作成
    //ホスト側でテストデータを準備
    ImageND inputImage(width, height, depth);
    float inputSum = 0.0f;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                inputImage.at(x, y, z) = gaussian(x, y, z, centerX, centerY, centerZ, inputSigma);
                inputSum += inputImage.at(x, y, z);
            }
        }
    }

    // 正規化
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                inputImage.at(x, y, z) /= inputSum;
            }
        }
    }

    std::cout << "input created" << std::endl;

    CUImageND cuInput(&inputImage);

    ImageND outputImage(width, height, depth);
    CUImageND cuOutput(&outputImage);

    SECTION("Deconvolution"){
        //Deconvolution前のデータを取得
        ImageND preDeconvolutionImage(width, height, depth);
        cuInput.copyToHost(&preDeconvolutionImage);
        std::cout << "start deconvolution" << std::endl;

        manipulator.Deconvolution(cuKernel, cuOutput);

        //Deconvolution後のデータを取得
        cuOutput.copyToHost(&outputImage);
        std::cout << "finish. check start..." << std::endl;

         // デコンボリューション後の画像がガウシアン分布になっているか確認
        float outputSigma = 0.0f;
        float sumOfSquaredDeviations = 0.0f;

        // デコンボリューション後の画像の中心からの距離とそのピクセル値の差の二乗和を計算
        for (int x = 0; x < width; ++x) {
            for (int y = 0; y < height; ++y) {
                for (int z = 0; z < depth; ++z) {
                    float dx = x - centerX;
                    float dy = y - centerY;
                    float dz = z - centerZ;
                    float distance = sqrt(dx * dx + dy * dy + dz * dz);

                    sumOfSquaredDeviations += outputImage.at(x, y, z) * distance * distance;
                }
            }
        }

        // 標準偏差（σ）を計算
        outputSigma = sqrt(sumOfSquaredDeviations / (width * height * depth));

        // 結果の確認（期待されるσ値と比較）
        float expectedSigma = sqrt(inputSigma * inputSigma - kernelSigma * kernelSigma); // 近似的な期待値
        float tolerance = 2.0f; // 許容誤差

        std::cout << "Expected Sigma: " << expectedSigma << std::endl;
        std::cout << "Output Sigma: " << outputSigma << std::endl;
        std::cout << "Original Sigma: " << inputSigma << std::endl;

        makeDirectory(".\\outputImage");
        saveImageAuto("./outputImage" , outputImage, 32, true);

        REQUIRE(abs(outputSigma - expectedSigma) < tolerance);
    }
}