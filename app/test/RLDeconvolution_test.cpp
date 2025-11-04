#include "Deconvolution/Deconvolution.h"
#include <vector>
#include <cmath>
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
#include <iomanip>
#include <random>

// --- 可視化用ヘルパー関数 (変更なし) ---
void save_slice_as_pgm(const std::string& filename, const std::vector<double>& slice, size_t H, size_t W) {
    std::ofstream ofs(filename);
    if (!ofs) {
        std::cerr << "Failed to open " << filename << " for writing." << std::endl;
        return;
    }
    double min_val = 1e9, max_val = -1e9;
    for (double v : slice) {
        if (v < min_val) min_val = v;
        if (v > max_val) max_val = v;
    }
    double range = max_val - min_val;
    if (range < 1e-9) range = 1.0;
    ofs << "P2\n" << W << " " << H << "\n255\n";
    for (size_t i = 0; i < slice.size(); ++i) {
        int val = static_cast<int>(255.0 * (slice[i] - min_val) / range);
        ofs << std::max(0, std::min(255, val)) << (i % W == W - 1 ? "\n" : " ");
    }
    std::cout << "Saved: " << filename << std::endl;
}
std::vector<double> get_xy_slice(const Vec3D& data, size_t D, size_t H, size_t W, size_t z_index) {
    std::vector<double> slice(H * W);
    for (size_t y = 0; y < H; ++y) for (size_t x = 0; x < W; ++x) slice[y * W + x] = data[z_index * H * W + y * W + x];
    return slice;
}
std::vector<double> get_xz_slice(const Vec3D& data, size_t D, size_t H, size_t W, size_t y_index) {
    std::vector<double> slice(D * W);
    for (size_t z = 0; z < D; ++z) for (size_t x = 0; x < W; ++x) slice[z * W + x] = data[z * H * W + y_index * W + x];
    return slice;
}

// --- データ生成用ヘルパー関数 ---

Vec3D create_anisotropic_gaussian_psf(size_t D, size_t H, size_t W, double sigma_z, double sigma_xy) {
    Vec3D kernel(D * H * W, 0.0);
    double sum = 0.0;
    long cD = D / 2; long cH = H / 2; long cW = W / 2;
    for (long z = 0; z < D; ++z) {
        for (long y = 0; y < H; ++y) {
            for (long x = 0; x < W; ++x) {
                long dz = z - cD; long dy = y - cH; long dx = x - cW;
                double val = std::exp(-(dx*dx + dy*dy)/(2.0*sigma_xy*sigma_xy) - (dz*dz)/(2.0*sigma_z*sigma_z));
                kernel[z * H * W + y * W + x] = val;
                sum += val;
            }
        }
    }
    for (double& val : kernel) val /= sum;
    return kernel;
}

// 直線状の飛跡を、指定した数の点群を一様分布サンプリングすることで生成
Vec3D create_line_track_from_points(size_t D, size_t H, size_t W, int num_points, double y_scatter_range) {
    Vec3D image(D * H * W, 5.0); // バックグラウンド輝度 5
    
    std::mt19937 gen(202); // シードを固定
    // 飛跡の線分上でサンプリングするための、0.0～1.0の一様分布
    std::uniform_real_distribution<> t_dist(0.0, 1.0); 
    // Y方向のばらつき
    std::uniform_real_distribution<> y_scatter(-y_scatter_range, y_scatter_range);

    // 飛跡の始点と終点 (XZ平面上)
    const double start_x = W * 0.5, end_x = W * 0.5;
    const double start_z = D * 0.15, end_z = D * 0.85;
    const double base_y = H / 2.0;

    // 始点から終点への方向ベクトル
    const double vec_x = end_x - start_x;
    const double vec_z = end_z - start_z;

    for (int i = 0; i < num_points; ++i) {
        // 線分上のランダムな位置パラメータ t を取得
        double t = t_dist(gen);
        
        // パラメータ t を使って線分上の座標を計算
        double px = start_x + t * vec_x;
        double pz = start_z + t * vec_z;
        
        // Y座標にのみランダムなばらつきを追加
        double py = base_y + y_scatter(gen);

        // 浮動小数点座標から最も近いピクセルのインデックスを計算
        long ix = static_cast<long>(std::round(px));
        long iy = static_cast<long>(std::round(py));
        long iz = static_cast<long>(std::round(pz));

        // 画像の範囲内に収まっているかチェック
        if (ix >= 0 && ix < W && iy >= 0 && iy < H && iz >= 0 && iz < D) {
            // そのピクセルの輝度を上げる
            image[iz * H * W + iy * W + ix] = 250.0;
        }
    }
    return image;
}


// FFTベースの畳み込みを行うヘルパー関数 (変更なし)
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
    const size_t D = 128, H = 32, W = 32; 
    
    std::cout << "--- 3D RL Deconvolution Demo (Point-Sampled Track) ---" << std::endl;
    std::cout << "Image Size: " << W << "x" << H << "x" << D << std::endl;

    // 2. データ準備
    std::cout << "1. Creating Truth Image (Sampling 1500 points on a line)..." << std::endl;
    Vec3D true_image = create_line_track_from_points(D, H, W, 30, 2.0); // 1500点の信号で飛跡を構成

    std::cout << "2. Creating PSF (Z-elongated Gaussian)..." << std::endl;
    Vec3D psf = create_anisotropic_gaussian_psf(D, H, W, 10.0, 2.0);

    std::cout << "3. Creating Observed Image (via FFT Convolution)..." << std::endl;
    Vec3D observed_image = convolve_fft(true_image, psf, D, H, W);
    
    // 3. 初期状態の保存
    std::cout << "\n--- Saving initial states to PGM files ---" << std::endl;
    save_slice_as_pgm("0_truth_xz.pgm", get_xz_slice(true_image, D, H, W, H/2), D, W);
    save_slice_as_pgm("1_observed_xz.pgm", get_xz_slice(observed_image, D, H, W, H/2), D, W);
    save_slice_as_pgm("2_psf_xz.pgm", get_xz_slice(psf, D, H, W, H/2), D, W);
    
    // YZ平面スライス (飛跡のY方向への散乱を確認)
    std::vector<double> yz_slice_truth(D*H);
    for(size_t z=0; z<D; ++z) for(size_t y=0; y<H; ++y) yz_slice_truth[z*H+y] = true_image[z*H*W + y*W + W/2];
    save_slice_as_pgm("0_truth_yz.pgm", yz_slice_truth, D, H);
    
    // 4. RLデコンボリューション実行
    RichardsonLucy3D rl_deconv(D, H, W, 0);
    int iterations = 30;
    std::cout << "\n--- Running Richardson-Lucy Deconvolution (" << iterations << " iterations) ---" << std::endl;
    Vec3D restored_image = rl_deconv.deconvolve(observed_image, psf, iterations);

    // 5. 結果の保存
    std::cout << "\n--- Saving restored images to PGM files ---" << std::endl;
    save_slice_as_pgm("3_restored_xz.pgm", get_xz_slice(restored_image, D, H, W, H/2), D, W);
    
    std::vector<double> yz_slice_observed(D*H);
    for(size_t z=0; z<D; ++z) for(size_t y=0; y<H; ++y) yz_slice_observed[z*H+y] = observed_image[z*H*W + y*W + W/2];
    save_slice_as_pgm("1_observed_yz.pgm", yz_slice_observed, D, H);
    
    std::vector<double> yz_slice_restored(D*H);
    for(size_t z=0; z<D; ++z) for(size_t y=0; y<H; ++y) yz_slice_restored[z*H+y] = restored_image[z*H*W + y*W + W/2];
    save_slice_as_pgm("3_restored_yz.pgm", yz_slice_restored, D, H);

    std::cout << "\nDone!" << std::endl;

    return 0;
}