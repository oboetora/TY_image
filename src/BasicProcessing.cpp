#include "Image/BasicProcessing.h"
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <unordered_map>
#include <limits> // 数値制限用
#include <filesystem> // パス操作用
#include <algorithm>
#include <numeric>
#include <omp.h>



void NormalizeImage(ImageND& input){
    //0~1に正規化
    float maxVal = 0.0f;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if(input.at(x, y, z) > maxVal) {
                    maxVal = input.at(x, y, z);
                }
            }
        }
    }
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                input.at(x, y, z) /= maxVal;
            }
        }
    }
}


void NormalizeImageSum1(ImageND& input){
    double sum = 0.0f;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                sum += input.at(x, y, z);
            }
        }
    }
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                input.at(x, y, z) /= static_cast<float>(sum);
            }
        }
    }
}
void ZeroClear(ImageND& input, float threshold){
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if(input.at(x, y, z) < threshold) {
                    input.at(x, y, z) = 0.0f;
                }
            }
        }
    }
}

void BackgroundClear(ImageND& input) {
    std::vector<float> rim;
    rim.reserve((input.width * input.height +
                 input.height * input.depth +
                 input.width * input.depth) * 2);

    // 外周画素を収集
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if (x == 0 || x == input.width-1 ||
                    y == 0 || y == input.height-1 ||
                    z == 0 || z == input.depth-1) {
                    rim.push_back(input.at(x, y, z));
                }
            }
        }
    }

    if (rim.empty()) return;

    // 背景を中央値で推定
    std::nth_element(rim.begin(), rim.begin() + rim.size()/2, rim.end());
    double background = rim[rim.size()/2];

    // 背景を引いて、負値は0にクリップ
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                float v = input.at(x, y, z) - (float)background;
                if (v < 0.0f) v = 0.0f;
                input.at(x, y, z) = v;
            }
        }
    }
}


float estimate_background(ImageND& input, int nslice) {
    const size_t N = static_cast<size_t>(input.width) * input.height;
    std::vector<float> data(N);

    for (int i = 0; i < input.height; i++) {
        for (int j = 0; j < input.width; j++) {
            int index = j + i * input.width;
            data[index] = input.at(j, i, nslice);
        }
    }

    size_t k = static_cast<size_t>(N * 0.05); // 上位5%
    if (k == 0) k = 1;

    std::nth_element(data.begin(), data.begin() + k, data.end(), std::greater<float>());
    float sum = std::accumulate(data.begin(), data.begin() + k, 0.0f);

    return sum / k;
}


void zaxis_shading_correction(ImageND& images) {
    Timer timer;
    const size_t N = static_cast<size_t>(images.width) * images.height;
    const int nimages = images.depth;

    std::vector<float> backgrounds(nimages);
    backgrounds.reserve(nimages);

   
    #pragma omp parallel for
    for (int i = 0; i < nimages; i++) {
        float bg = estimate_background(images, i);
        backgrounds[i] = bg;
    }


    // 全体の基準値
    float global_bg = std::accumulate(backgrounds.begin(), backgrounds.end(), 0.0f) 
                      / backgrounds.size();

    // 補正（スケーリング方式）

    #pragma omp parallel for
    for (int i = 0; i < nimages; i++) {
        float scale = global_bg / backgrounds[i];
        float* slice_ptr = images.data + static_cast<size_t>(i) * N;
        for (size_t j = 0; j < N; j++) {
            slice_ptr[j] *= scale;
        }
    }

}
