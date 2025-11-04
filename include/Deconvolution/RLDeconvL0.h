#ifndef PURE_CLEAN_H
#define PURE_CLEAN_H

#include <iostream>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <cmath>

using Vec3D = std::vector<double>;

/**
 * @class PureCLEAN
 * @brief 純粋なCLEANアルゴリズムによる3Dデコンボリューション
 */
class PureCLEAN {
public:
    PureCLEAN(size_t depth, size_t height, size_t width)
        : D(depth), H(height), W(width), total_size(D * H * W) {
        if (D == 0 || H == 0 || W == 0) throw std::invalid_argument("Image dimensions must be non-zero.");
    }

    /**
     * @brief 純粋なCLEANデコンボリューションを実行する
     * @param observed_image 観測画像
     * @param psf 点像分布関数
     * @param max_peaks 検出するピークの最大数
     * @param clean_gain ピークの引き算を行う際のゲイン（0.1～1.0）
     * @param stop_threshold この輝度値を下回ったら探索を終了する
     * @return 復元された画像 (f) - クリーンコンポーネントのみ
     */
    Vec3D deconvolve(const Vec3D& observed_image, const Vec3D& psf, int max_peaks, double clean_gain, double stop_threshold) {
        
        Vec3D residual = observed_image; // 残差画像
        Vec3D clean_components(total_size, 0.0); // 検出した点信号を格納する画像

        // 引き算で使うために、PSFをfftshiftしておく
        Vec3D shifted_psf = fftshift(psf);

        for (int p = 0; p < max_peaks; ++p) {
            // 1. 残差画像から最も明るいピークを探す
            double max_val = -1.0;
            size_t max_idx = 0;
            for (size_t i = 0; i < total_size; ++i) {
                if (residual[i] > max_val) {
                    max_val = residual[i];
                    max_idx = i;
                }
            }
            
            // ピークの明るさが停止閾値を下回ったら終了
            if (max_val < stop_threshold) {
                std::cout << "\nPeak intensity (" << max_val << ") is below stop_threshold (" << stop_threshold << "). Stopping." << std::endl;
                break;
            }
            
            // 2. ピークを記録し、残差画像からその影響を引き算
            double peak_intensity = max_val * clean_gain;
            clean_components[max_idx] += peak_intensity;

            std::cout << "Peak " << p + 1 << "/" << max_peaks 
                      << ": Found peak at index " << max_idx << " with intensity " << max_val 
                      << ". Subtracting " << peak_intensity << "." << std::endl;
            
            // 3. PSFを引き算
            for(size_t i=0; i<total_size; ++i) {
                size_t z = i / (H*W), y = (i / W) % H, x = i % W;
                size_t pz = max_idx / (H*W), py = (max_idx / W) % H, px = max_idx % W;
                long shift_z = z - pz; long shift_y = y - py; long shift_x = x - px;
                size_t psf_z = (shift_z + D) % D;
                size_t psf_y = (shift_y + H) % H;
                size_t psf_x = (shift_x + W) % W;
                size_t psf_idx = psf_z * H * W + psf_y * W + psf_x;
                
                residual[i] -= shifted_psf[psf_idx] * peak_intensity;
                
                // 負の値にならないようにクリップ（オプションだが安定化に寄与）
                // if (residual[i] < 0) residual[i] = 0;
            }
        }
        
        return clean_components;
    }

private:
    size_t D, H, W, total_size;

    Vec3D fftshift(const Vec3D& in) {
        Vec3D out(total_size);
        size_t cD = D / 2, cH = H / 2, cW = W / 2;
        for (size_t z = 0; z < D; ++z) for (size_t y = 0; y < H; ++y) for (size_t x = 0; x < W; ++x) {
            size_t nz = (z + cD) % D, ny = (y + cH) % H, nx = (x + cW) % W;
            out[nz*H*W + ny*W + nx] = in[z*H*W + y*W + x];
        }
        return out;
    }
};

#endif // PURE_CLEAN_H