#include "Image/Filter.h"
#include <vector>
#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <numeric>
#include <functional>

// std::vector<double> createGaussianKernel(int size, int dimention, std::function<double(const std::vector<int>&)> calc_value_func){
//     //kernelサイズ計算
//     size_t kernel_size_t = size;
//     size_t total_size = 1;
//     for (int i = 0; i < dimention; ++i){
//         total_size *= kernel_size_t;
//     }

//     std::vector<double> kernel(total_size);
//     std::vector<int> coords(dimention) ; //各点の座標格納
//     double sum = 0.0;
//     int half_size = size / 2;

//     //1次元ループで全ての座標を計算
//     for (size_t i = 0; i < total_size; ++i){
//         //座標を計算
//         size_t temp = i;
//         for (int j = 0; j < dimention; ++j) {
//             //iをkernel_size_tで割ったあまりがindex
//             int pos = temp % kernel_size_t;
//             coords[j] = pos - half_size;
//             temp /= kernel_size_t;
//         }

//         double value = calc_value_func(coords);
//         kernel[i] = value;
//         sum += value;
//     }

//     //正規化
//     for (double& value : kernel) {
//         value /= sum;
//     }

//     return kernel;
// }

// //ガウシアンフィルタ
// ImageND gaussianFilter(const ImageND& inputImage, int filterSize, double sigma){
//     //フィルタサイズのチェック
//     if(filterSize % 2 == 0 || filterSize < 1) {
//         throw std::invalid_argument("Filter size must be a positive odd number.");
//     }

//     ImageND output(inputImage.width, inputImage.height, inputImage.depth);

//     // カーネルの生成
//     std::vector<double> kernel;
//     if(inputImage.depth == 1) {
//         //2Dの場合
//         kernel = createGaussianKernel(filterSize, 2, [sigma](const std::vector<int>& coords) {
//             return std::exp(-(coords[0] * coords[0] + coords[1] * coords[1]) / (2 * sigma * sigma));
//         });
//     } else {
//         //3Dの場合
//         kernel = createGaussianKernel(filterSize, 3, [sigma](const std::vector<int>& coords) {
//             return std::exp(-(coords[0] * coords[0] + coords[1] * coords[1] + coords[2] * coords[2]) / (2 * sigma * sigma));
//         });
//     }

//     //畳み込み演算の実行
//     int halfSize = filterSize / 2;
//     if(inputImage.depth == 1) {
//         //2Dの場合
//         for (int y = 0; y < inputImage.height; ++y) {
//             for (int x = 0; x < inputImage.width; ++x) {
//                 double sum = 0.0;
//                 for (int ky = -halfSize; ky <= halfSize; ++ky) {
//                     for (int kx = -halfSize; kx <= halfSize; ++kx) {
//                         int nx = std::clamp(x + kx, 0, inputImage.width - 1);
//                         int ny = std::clamp(y + ky, 0, inputImage.height - 1);
//                         sum += inputImage.at(nx, ny) * kernel[(ky + halfSize) * filterSize + (kx + halfSize)];
//                     }
//                 }
//                 output.at(x, y) = static_cast<float>(sum);
//             }
//         }
//     } else {
//         //3Dの場合
//         for (int z = 0; z < inputImage.depth; ++z) {
//             for (int y = 0; y < inputImage.height; ++y) {
//                 for (int x = 0; x < inputImage.width; ++x) {
//                     double sum = 0.0;
//                     for (int kz = -halfSize; kz <= halfSize; ++kz) {
//                         for (int ky = -halfSize; ky <= halfSize; ++ky) {
//                             for (int kx = -halfSize; kx <= halfSize; ++kx) {
//                                 int nx = std::clamp(x + kx, 0, inputImage.width - 1);
//                                 int ny = std::clamp(y + ky, 0, inputImage.height - 1);
//                                 int nz = std::clamp(z + kz, 0, inputImage.depth - 1);
//                                 sum += inputImage.at(nx, ny, nz) * kernel[(kz + halfSize) * filterSize * filterSize + (ky + halfSize) * filterSize + (kx + halfSize)];
//                             }
//                         }
//                     }
//                     output.at(x, y, z) = static_cast<float>(sum);
//                 }
//             }
//         }
//     }
//     return output;
// }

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
