// --- main.cppの先頭部分 ---
#include "Deconvolution/RLDeconvL0.h" // RL3Dの代わりにこちらをインクルード
#include <vector>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <iomanip>
#include <random>
#include "pocketfft_hdronly.h"

// convolve_fft関数で必要となる型定義を追加
using Vec3D = std::vector<double>;
using Cpx3D = std::vector<std::complex<double>>;

void save_slice_as_pgm(const std::string& filename, const std::vector<double>& slice, size_t H, size_t W) {
    std::ofstream ofs(filename);
    if (!ofs) { std::cerr << "Failed to open " << filename << " for writing." << std::endl; return; }
    double min_val = 1e9, max_val = -1e9;
    for (double v : slice) { if (v < min_val) min_val = v; if (v > max_val) max_val = v; }
    double range = max_val - min_val;
    if (range < 1e-9) range = 1.0;
    ofs << "P2\n" << W << " " << H << "\n255\n";
    for (size_t i = 0; i < slice.size(); ++i) {
        int val = static_cast<int>(255.0 * (slice[i] - min_val) / range);
        ofs << std::max(0, std::min(255, val)) << (i % W == W - 1 ? "\n" : " ");
    }
    std::cout << "Saved: " << filename << std::endl;
}
std::vector<double> get_xz_slice(const Vec3D& data, size_t D, size_t H, size_t W, size_t y_index) {
    std::vector<double> slice(D * W);
    for (size_t z = 0; z < D; ++z) for (size_t x = 0; x < W; ++x) slice[z * W + x] = data[z * H * W + y_index * W + x];
    return slice;
}
Vec3D create_anisotropic_gaussian_psf(size_t D, size_t H, size_t W, double sigma_z, double sigma_xy) {
    Vec3D kernel(D * H * W, 0.0);
    double sum = 0.0;
    long cD = D / 2, cH = H / 2, cW = W / 2;
    for (long z = 0; z < D; ++z) for (long y = 0; y < H; ++y) for (long x = 0; x < W; ++x) {
        long dz = z - cD; long dy = y - cH; long dx = x - cW;
        double val = std::exp(-(dx*dx + dy*dy)/(2.0*sigma_xy*sigma_xy) - (dz*dz)/(2.0*sigma_z*sigma_z));
        kernel[z * H * W + y * W + x] = val;
        sum += val;
    }
    for (double& val : kernel) val /= sum;
    return kernel;
}
Vec3D create_line_track_from_points(size_t D, size_t H, size_t W, int num_points, double y_scatter_range, double point_intensity, double background_level) {
    Vec3D image(D * H * W, background_level);
    std::mt19937 gen(202); 
    std::uniform_real_distribution<> t_dist(0.0, 1.0); 
    std::uniform_real_distribution<> y_scatter(-y_scatter_range, y_scatter_range);
    const double start_x = W * 0.15, end_x = W * 0.2;
    const double start_z = D * 0.15, end_z = D * 0.85;
    const double base_y = H / 2.0;
    const double vec_x = end_x - start_x;
    const double vec_z = end_z - start_z;
    for (int i = 0; i < num_points; ++i) {
        double t = t_dist(gen);
        double px = start_x + t * vec_x;
        double pz = start_z + t * vec_z;
        double py = base_y + y_scatter(gen);
        long ix = static_cast<long>(std::round(px));
        long iy = static_cast<long>(std::round(py));
        long iz = static_cast<long>(std::round(pz));
        if (ix >= 0 && ix < W && iy >= 0 && iy < H && iz >= 0 && iz < D) {
            image[iz * H * W + iy * W + ix] += point_intensity; 
        }
    }
    return image;
}
Vec3D convolve_fft(const Vec3D& image, const Vec3D& psf, size_t D, size_t H, size_t W) {
    pocketfft::shape_t shape_in = {D, H, W};
    pocketfft::shape_t shape_out = {D, H, W/2 + 1};
    pocketfft::shape_t axes = {0, 1, 2};
    size_t complex_size = D * H * (W/2+1);
    Cpx3D fft_image(complex_size), fft_psf(complex_size), fft_result(complex_size);
    Vec3D result(D*H*W);
    pocketfft::stride_t stride_r(3), stride_c(3);
    stride_r[0] = H*W*sizeof(double); stride_r[1] = W*sizeof(double); stride_r[2] = sizeof(double);
    stride_c[0] = H*shape_out[2]*sizeof(std::complex<double>); stride_c[1] = shape_out[2]*sizeof(std::complex<double>); stride_c[2] = sizeof(std::complex<double>);
    pocketfft::r2c(shape_in, stride_r, stride_c, axes, pocketfft::FORWARD, image.data(), fft_image.data(), 1.0);
    Vec3D shifted_psf(D*H*W);
    size_t cD = D / 2, cH = H / 2, cW = W / 2;
    for (size_t z = 0; z < D; ++z) for (size_t y = 0; y < H; ++y) for (size_t x = 0; x < W; ++x) {
        size_t nz = (z + cD) % D, ny = (y + cH) % H, nx = (x + cW) % W;
        shifted_psf[nz*H*W + ny*W + nx] = psf[z*H*W + y*W + x];
    }
    pocketfft::r2c(shape_in, stride_r, stride_c, axes, pocketfft::FORWARD, shifted_psf.data(), fft_psf.data(), 1.0);
    for(size_t i=0; i<complex_size; ++i) fft_result[i] = fft_image[i] * fft_psf[i];
    pocketfft::c2r(shape_in, stride_c, stride_r, axes, pocketfft::BACKWARD, fft_result.data(), result.data(), 1.0 / (D*H*W));
    return result;
}


int main() {
    // 1. 設定
    const size_t D = 128, H = 64, W = 64; 
    const double BACKGROUND_LEVEL = 5.0;
    
    std::cout << "--- 3D Pure CLEAN Deconvolution Demo ---" << std::endl;
    
    // 2. データ準備
    std::cout << "1. Creating Truth Image..." << std::endl;
    Vec3D true_image = create_line_track_from_points(D, H, W, 30, 2.0, 5000.0, BACKGROUND_LEVEL);
    std::cout << "2. Creating PSF..." << std::endl;
    Vec3D psf = create_anisotropic_gaussian_psf(D, H, W, 5.0, 1.0);
    std::cout << "3. Creating Observed Image..." << std::endl;
    Vec3D observed_image = convolve_fft(true_image, psf, D, H, W);
    
    // 3. 初期状態の保存
    std::cout << "\n--- Saving initial states... ---" << std::endl;
    save_slice_as_pgm("0_truth_xz.pgm", get_xz_slice(true_image, D, H, W, H/2), D, W);
    save_slice_as_pgm("1_observed_xz.pgm", get_xz_slice(observed_image, D, H, W, H/2), D, W);
    
    // 4. ★★★ Pure CLEAN デコンボリューション実行 ★★★
    PureCLEAN clean_deconv(D, H, W);
    int max_peaks = 10000;
    double clean_gain = 0.1;   // 高めのゲインで積極的に引き算
    double stop_threshold = BACKGROUND_LEVEL * 1.5; // 背景より少し高い輝度で停止

    std::cout << "\n--- Running Pure CLEAN Deconvolution ---" << std::endl;
    std::cout << "Max Peaks: " << max_peaks << ", Gain: " << clean_gain << ", Stop Threshold: " << stop_threshold << std::endl;
    
    Vec3D restored_image = clean_deconv.deconvolve(observed_image, psf, max_peaks, clean_gain, stop_threshold);

    // オプション: 最終結果を少しだけぼかして見やすくする (Clean Beam)
    std::cout << "\n--- Convolving with clean beam for visualization... ---" << std::endl;
    // 背景輝度を復元画像に加算してから畳み込む
    for(auto& val : restored_image) val += BACKGROUND_LEVEL;
    Vec3D final_image = convolve_fft(restored_image, create_anisotropic_gaussian_psf(D,H,W, 0.8, 0.8), D, H, W);

    // 5. 結果の保存
    std::cout << "\n--- Saving restored images... ---" << std::endl;
    save_slice_as_pgm("4_clean_components_xz.pgm", get_xz_slice(restored_image, D, H, W, H/2), D, W);
    save_slice_as_pgm("4_restored_CLEAN_xz.pgm", get_xz_slice(final_image, D, H, W, H/2), D, W);

    std::cout << "\nDone!" << std::endl;
    
    return 0;
}

// 他のヘルパー関数は変更なし
// ...