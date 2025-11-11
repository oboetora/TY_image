#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Image/CUImageND.h"
#include "Image/ImageND.h"

#include "FFT/CuFFTWrapper.h"
#include "FFT/CudaConvolutionManipulator.h"
#include <cmath>
#include <iostream>

#define M_PI 3.14159265

TEST_CASE("CUImageND and CuFFTWrapper Combination", "[CuFFTWrapper]") {
    int width = 32;
    int height = 20;
    int depth = 10;
    std::cout << __LINE__ << std::endl;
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
    std::cout << __LINE__ << std::endl;

    // GPU にデータを転送
    CUImageND cuImage(&inputImage);

    //FFTの結果を格納するメモリを確保
    CUImageND cuImage_fft(width,height,depth,true);

    std::cout << __LINE__ << std::endl;

    // CuFFTWrapper のインスタンスを作成
    CuFFTWrapper fft;
    std::cout << __LINE__ << std::endl;

    // Forward FFT を実行
    fft.forwardFFT(cuImage, cuImage_fft);
    std::cout << __LINE__ << std::endl;

    // Inverse FFT を実行
    fft.inverseFFT(cuImage_fft, cuImage);
    std::cout << __LINE__ << std::endl;

    // 結果をホストメモリにコピー
    ImageND outputImage(width, height, depth);
    cuImage.scale(1.0f/(width*height*depth));
    cuImage.copyToHost(&outputImage);
    std::cout << __LINE__ << std::endl;
    

    // テストデータと処理結果を比較
    float tolerance = 0.01f;  // 許容誤差
    bool success = true;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                // std::cout << outputImage.at(x, y, z) << " : " << copiedinputImage.at(x,y,z) << std::endl;
                if(!(outputImage.at(x, y, z) == Approx(copiedinputImage.at(x, y, z)).epsilon(tolerance))){
                    success = false;
                }
            }
        }
    }
    std::cout << __LINE__ << std::endl;

    if(success){
         std::cout << "test success" << std::endl;
    }
}

TEST_CASE("CudaConvolutionManipulator Combination Test", "[CudaConvolutionManipulator]") {
    // テストに使用する画像のサイズ
    int width = 120;
    int height = 100;
    int depth = 100;
    // 1. カーネル画像の生成
    ImageND kernelImage(width, height, depth);
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                kernelImage.at(x, y, z) = sin(2.0 * M_PI * x / width) + cos(2.0 * M_PI * y / height) + sin(2.0 * M_PI * z / depth);
            }
        }
    }
    std::cout << "kernel created" << std::endl;
    // 2. ノイズ画像の生成（オプション）
    ImageND noisePatternImage(width, height, depth);
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                noisePatternImage.at(x, y, z) = cos(2.0 * M_PI * x / width) - sin(2.0 * M_PI * y / height) + cos(2.0 * M_PI * z / depth);
            }
        }
    }
    std::cout << "noise created" << std::endl;

    // 3. CUImageND オブジェクトを作成
    CUImageND cuKernel(&kernelImage);
    std::optional<ImageND> noise(noisePatternImage);

    // 4. CudaConvolutionManipulator オブジェクトを作成
    CudaConvolutionManipulator manipulator(kernelImage,noise);

    // 5. CUImageND オブジェクトを2つ作成
    //ホスト側でテストデータを準備
    ImageND inputImage(width, height, depth);
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            for (int z = 0; z < depth; ++z) {
                inputImage.at(x, y, z) = sin(2.0 * M_PI * x / width) + cos(2.0 * M_PI * y / height) + sin(2.0 * M_PI * z / depth);
            }
        }
    }

    std::cout << "input created" << std::endl;

    CUImageND cuInput(&inputImage);

    ImageND outputImage(width, height, depth);
    CUImageND cuOutput(&outputImage);

    // 6. CudaConvolutionManipulator の Convolution メソッドを呼び出す
    // SECTION("Convolution"){
    //     //convolution前のデータを取得
    //     ImageND preConvolutionImage(width, height, depth);
    //     cuInput.copyToHost(&preConvolutionImage);

    //     manipulator.Convolution(cuInput,cuOutput);
    //     //convolution後のデータを取得
    //     cuOutput.copyToHost(&outputImage);

    //     // Convolutionの結果、画像データが変化していることを確認
    //     bool changed = false;
    //     float tolerance = 0.001f;
    //     for (int x = 0; x < width; ++x) {
    //         for (int y = 0; y < height; ++y) {
    //             for (int z = 0; z < depth; ++z) {
    //                 if (abs(preConvolutionImage.at(x, y, z) - outputImage.at(x, y, z)) > tolerance) {
    //                     changed = true;
    //                     break;
    //                 }
    //             }
    //             if (changed) break;
    //         }
    //         if (changed) break;
    //     }

    //     REQUIRE(changed == true);
    // }
    SECTION("Deconvolution"){
        //Deconvolution前のデータを取得
        ImageND preDeconvolutionImage(width, height, depth);
        cuInput.copyToHost(&preDeconvolutionImage);
        std::cout << "start deconvolution" << std::endl;

        manipulator.Deconvolution(cuInput,cuOutput);

        //Deconvolution後のデータを取得
        cuOutput.copyToHost(&outputImage);
        std::cout << "finish. check start..." << std::endl;

        //Deconvolutionの結果、画像データが変化していることを確認
        bool changed = true;
        float tolerance = 0.001f;
        for (int x = 0; x < width; ++x) {
            for (int y = 0; y < height; ++y) {
                for (int z = 0; z < depth; ++z) {
                    if (abs(preDeconvolutionImage.at(x, y, z) - outputImage.at(x, y, z)) < tolerance) {
                        changed = false;
                        break;
                    }
                }
                if (!changed) break;
            }
            if (!changed) break;
        }
        REQUIRE(!changed == true);
    }
}