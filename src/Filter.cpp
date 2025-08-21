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


//内部実装用の名前空間
namespace internal {

    //量子化の際に元のfloat値の範囲を保持する構造体
    struct ValueRange{
        float min_val;
        float max_val;
    };

    // float画像を10bit整数（としてfloatに格納）に量子化する
    ImageND quantize_to_10bit(const ImageND& float_image, ValueRange& out_range) {
        if (float_image.size() == 0) return ImageND(float_image.width, float_image.height, float_image.depth);

        // 1. 画像全体の最小値と最大値を探す
        out_range.min_val = float_image.data[0];
        out_range.max_val = float_image.data[0];
        for (size_t i = 1; i < float_image.size(); ++i) {
            if (float_image.data[i] < out_range.min_val) out_range.min_val = float_image.data[i];
            if (float_image.data[i] > out_range.max_val) out_range.max_val = float_image.data[i];
        }

        ImageND uint10_image(float_image.width, float_image.height, float_image.depth);
        float range_diff = out_range.max_val - out_range.min_val;

        // 全ピクセルが同じ値の場合の例外処理
        if (range_diff < 1e-6f) {
            // そのまま0で埋められた画像を返す
            return uint10_image;
        }

        // 2. 各ピクセルを [0, 1023] の範囲にマッピング
        const float inv_range_diff = 1.0f / range_diff;
        for (size_t i = 0; i < float_image.size(); ++i) {
            float normalized_val = (float_image.data[i] - out_range.min_val) * inv_range_diff;
            uint10_image.data[i] = static_cast<float>(static_cast<uint16_t>(normalized_val * 1023.0f + 0.5f));
        }

        return uint10_image;
    }

    // 10bit整数画像（としてfloatに格納）を元のfloat範囲に逆量子化する
    ImageND dequantize_from_10bit(const ImageND& uint10_image, const ValueRange& range) {
        ImageND float_image(uint10_image.width, uint10_image.height, uint10_image.depth);
        float range_diff = range.max_val - range.min_val;

        if (range_diff < 1e-6f) {
            for (size_t i = 0; i < float_image.size(); ++i) {
                float_image.data[i] = range.min_val;
            }
            return float_image;
        }

        const float inv_max_val = 1.0f / 1023.0f;
        for (size_t i = 0; i < uint10_image.size(); ++i) {
            float normalized_val = static_cast<uint16_t>(uint10_image.data[i]) * inv_max_val;
            float_image.data[i] = normalized_val * range_diff + range.min_val;
        }
        
        return float_image;
    }


    /**
     * @brief 10bit量子化済み画像に対するメディアンフィルタのコア実装
     * @note この関数は直接呼ばず、ラッパーのmedianFilterから使用する
     */
    ImageND medianFilter_10bit_impl(const ImageND& uint10_input, int filterSize) {
        ImageND output(uint10_input.width, uint10_input.height, uint10_input.depth);
        const int halfSize = filterSize / 2;

        // 10bit解像度なのでヒストグラムのサイズは1024
        std::vector<int> histogram(1024, 0);

        if (uint10_input.depth == 1) { // 2D Case
            const int kernel_elem_count = filterSize * filterSize;
            const int median_threshold = (kernel_elem_count / 2) + 1;

            for (int y = 0; y < uint10_input.height; ++y) {
                std::fill(histogram.begin(), histogram.end(), 0);
                // 行の先頭でヒストグラムを構築
                for (int ky = -halfSize; ky <= halfSize; ++ky) {
                    for (int kx = -halfSize; kx <= halfSize; ++kx) {
                        int ny = std::clamp(y + ky, 0, uint10_input.height - 1);
                        int nx = std::clamp(0 + kx, 0, uint10_input.width - 1);
                        histogram[static_cast<uint16_t>(uint10_input.at(nx, ny))]++;
                    }
                }

                for (int x = 0; x < uint10_input.width; ++x) {
                    int count = 0;
                    for (int i = 0; i < 1024; ++i) {
                        count += histogram[i];
                        if (count >= median_threshold) {
                            output.at(x, y) = static_cast<float>(i);
                            break;
                        }
                    }

                    if (x < uint10_input.width - 1) {
                        int leaving_col_x = x - halfSize;
                        int entering_col_x = x + halfSize + 1;
                        for (int ky = -halfSize; ky <= halfSize; ++ky) {
                            //差分更新
                            int ny = std::clamp(y + ky, 0, uint10_input.height - 1);
                            int l_nx = std::clamp(leaving_col_x, 0, uint10_input.width - 1);
                            int e_nx = std::clamp(entering_col_x, 0, uint10_input.width - 1);
                            //histogram法
                            histogram[static_cast<uint16_t>(uint10_input.at(l_nx, ny))]--;
                            histogram[static_cast<uint16_t>(uint10_input.at(e_nx, ny))]++;
                        }
                    }
                }
            }
        } else { // 3D Case
            const int kernel_elem_count = filterSize * filterSize * filterSize;
            const int median_threshold = (kernel_elem_count / 2) + 1;

            for (int z = 0; z < uint10_input.depth; ++z) {
                for (int y = 0; y < uint10_input.height; ++y) {
                    std::fill(histogram.begin(), histogram.end(), 0);
                    // ラインの先頭でヒストグラムを構築
                    for (int kz = -halfSize; kz <= halfSize; ++kz) {
                        for (int ky = -halfSize; ky <= halfSize; ++ky) {
                            for (int kx = -halfSize; kx <= halfSize; ++kx) {
                                int nz = std::clamp(z + kz, 0, uint10_input.depth - 1);
                                int ny = std::clamp(y + ky, 0, uint10_input.height - 1);
                                int nx = std::clamp(0 + kx, 0, uint10_input.width - 1);
                                histogram[static_cast<uint16_t>(uint10_input.at(nx, ny, nz))]++;
                            }
                        }
                    }

                    for (int x = 0; x < uint10_input.width; ++x) {
                        int count = 0;
                        for (int i = 0; i < 1024; ++i) {
                            count += histogram[i];
                            if (count >= median_threshold) {
                                output.at(x, y, z) = static_cast<float>(i);
                                break;
                            }
                        }
                        
                        if (x < uint10_input.width - 1) {
                            int leaving_plane_x = x - halfSize;
                            int entering_plane_x = x + halfSize + 1;
                            for (int kz = -halfSize; kz <= halfSize; ++kz) {
                                for (int ky = -halfSize; ky <= halfSize; ++ky) {
                                    int nz = std::clamp(z + kz, 0, uint10_input.depth - 1);
                                    int ny = std::clamp(y + ky, 0, uint10_input.height - 1);
                                    int l_nx = std::clamp(leaving_plane_x, 0, uint10_input.width - 1);
                                    int e_nx = std::clamp(entering_plane_x, 0, uint10_input.width - 1);
                                    histogram[static_cast<uint16_t>(uint10_input.at(l_nx, ny, nz))]--;
                                    histogram[static_cast<uint16_t>(uint10_input.at(e_nx, ny, nz))]++;
                                }
                            }
                        }
                    }
                }
            }
        }
        return output;
    }

} // namespace internal


// 公開インターフェースとしてのmedianFilter
ImageND medianFilter(const ImageND& inputImage, int filterSize) {
    if (filterSize % 2 == 0 || filterSize < 1) {
        throw std::invalid_argument("Filter size must be a positive odd number.");
    }
    
    // 1. 量子化 (Float -> 10bit Integer)
    internal::ValueRange range;
    ImageND uint10_image = internal::quantize_to_10bit(inputImage, range);

    // 2. 10bit画像に対してフィルタを適用
    ImageND uint10_filtered = internal::medianFilter_10bit_impl(uint10_image, filterSize);

    // 3. 逆量子化 (10bit Integer -> Float)
    return internal::dequantize_from_10bit(uint10_filtered, range);
}