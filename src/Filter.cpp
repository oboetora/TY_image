#include "Image/Filter.h"
#include <vector>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <numeric>
#include <functional>


std::vector<double> create1DGaussianKernel(int size,double sigma){
    std::vector<double> kernel(size);
    double sum = 0.0;
    int half_size = size / 2;
    for(int i = 0;i<size;++i){
        int x = i - half_size;
        double value = std::exp(-(x * x) / (2 * sigma * sigma));
        kernel[i] = value;
        sum += value;
    }
    // 正規化
    for(double& value : kernel) {
        value /= sum;
    }
    return kernel;
}

ImageND gaussianFilter(const ImageND& input_image,int filter_size, double sigma) {
    if (filter_size % 2 == 0 || filter_size < 1) {
        throw std::invalid_argument("Filter size must be a positive odd number.");
    }

    auto kernel_1D = create1DGaussianKernel(filter_size, sigma);
    int half_size = filter_size / 2;

    //中間バッファ
    ImageND temp(input_image.width, input_image.height, input_image.depth);
    ImageND output_2D(input_image.width, input_image.height, input_image.depth);
    ImageND output_3D(input_image.width, input_image.height, input_image.depth);

    //x方向のたたみ込み
    for(int z = 0; z < input_image.depth; ++z) {
        for (int y = 0; y < input_image.height; ++y) {
            for (int x = 0; x < input_image.width; ++x) {
                double sum = 0.0;
                for (int kx = -half_size; kx <= half_size; ++kx) {
                    int nx = std::clamp(x + kx, 0, input_image.width - 1);
                    sum += input_image.at(nx, y, z) * kernel_1D[kx + half_size];
                }
                temp.at(x, y, z) = static_cast<float>(sum);
            }
        }
    }

    //y方向のたたみ込み
    for(int z = 0; z < input_image.depth; ++z) {
        for (int x = 0; x < input_image.width; ++x) {
            for (int y = 0; y < input_image.height; ++y) {
                double sum = 0.0;
                for (int ky = -half_size; ky <= half_size; ++ky) {
                    int ny = std::clamp(y + ky, 0, input_image.height - 1);
                    sum += temp.at(x, ny, z) * kernel_1D[ky + half_size];
                }
                output_2D.at(x, y, z) = static_cast<float>(sum);
            }
        }
    }

    //2Dの場合終了
    if (input_image.depth == 1) {
        return output_2D;
    }

    
    //z方向のたたみ込み
    for(int y = 0; y < input_image.height; ++y) {
        for (int x = 0; x < input_image.width; ++x) {
            for (int z = 0; z < input_image.depth; ++z) {
                double sum = 0.0;
                for (int kz = -half_size; kz <= half_size; ++kz) {
                    int nz = std::clamp(z + kz, 0, input_image.depth - 1);
                    sum += output_2D.at(x, y, nz) * kernel_1D[kz + half_size];
                }
                output_3D.at(x, y, z) = static_cast<float>(sum);
            }
        }
    }

    return output_3D;
}


//メディアンフィルタ
ImageND medianFilter(const ImageND& inputImage, int filterSize){
    //フィルタサイズのチェック
    if(filterSize % 2 == 0 || filterSize < 1){
        throw std::invalid_argument("Filter size must be a positive odd number.");
    }
    ImageND output(inputImage.width, inputImage.height, inputImage.depth);
    int halfSize = filterSize / 2;

    size_t kernel_size_t = filterSize;
    size_t neighbors_capacity = (inputImage.depth == 1) ? (kernel_size_t * kernel_size_t) : (kernel_size_t * kernel_size_t * kernel_size_t);
    std::vector<float> neighbors;
    neighbors.reserve(neighbors_capacity);

    if(inputImage.depth == 1) {
        //2Dの場合
        for (int y = 0; y < inputImage.height; ++y) {
            for (int x = 0; x < inputImage.width; ++x) {
                neighbors.clear();
                for (int ky = -halfSize; ky <= halfSize; ++ky) {
                    for (int kx = -halfSize; kx <= halfSize; ++kx) {
                        int nx = x + kx;
                        int ny = y + ky;
                        if (nx >= 0 && nx < inputImage.width && ny >= 0 && ny < inputImage.height) {
                            neighbors.push_back(inputImage.at(nx, ny));
                        }
                    }
                }
                if(!neighbors.empty()) {
                    auto median_it = neighbors.begin() + neighbors.size() / 2;
                    std::nth_element(neighbors.begin(), median_it, neighbors.end());
                    output.at(x, y) = *median_it;
                }
            }
        }
    } else {
        //3Dの場合
        for (int z = 0; z < inputImage.depth; ++z) {
            for (int y = 0; y < inputImage.height; ++y) {
                for (int x = 0; x < inputImage.width; ++x) {
                    neighbors.clear();
                    for (int kz = -halfSize; kz <= halfSize; ++kz) {
                        for (int ky = -halfSize; ky <= halfSize; ++ky) {
                            for (int kx = -halfSize; kx <= halfSize; ++kx) {
                                int nx = x + kx;
                                int ny = y + ky;
                                int nz = z + kz;
                                if (nx >= 0 && nx < inputImage.width && ny >= 0 && ny < inputImage.height && nz >= 0 && nz < inputImage.depth) {
                                    neighbors.push_back(inputImage.at(nx, ny, nz));
                                }
                            }
                        }
                    }
                    if(!neighbors.empty()) {
                        auto median_it = neighbors.begin() + neighbors.size() / 2;
                        std::nth_element(neighbors.begin(), median_it, neighbors.end());
                        output.at(x, y, z) = *median_it;
                    }
                }
            }
        }
    }

    return output;
}
