#include "NR3/ConvolutionManipulator.h"
#include "pocketfft_hdronly.h"
#include <vector>
#include <stdexcept>
#include <memory>

void ConvolutionManipulator::fft_r2c(const ImageND& input, Complex3DArray& output) {
    // 入力サイズの取得とバリデーション
    width = input.getWidth();
    height = input.getHeight();
    depth = input.getDepth();
    
    if (width <= 0 || height <= 0 || depth <= 0) {
        throw std::invalid_argument("Invalid input dimensions");
    }

    // 出力配列のリサイズ（FFTの複素出力サイズに合わせる）
    // NOTE: pocketfft は最後の次元（この場合はwidth）の半分+1のサイズを使用
    const std::size_t complex_width = width / 2 + 1;
    output.resize(complex_width, height, depth);

    // pocketfft用のパラメータ設定
    pocketfft::shape_t shape = { 
        static_cast<size_t>(depth),
        static_cast<size_t>(height), 
        static_cast<size_t>(width) 
    };
    pocketfft::shape_t axes = { 0, 1, 2 };  // 3次元すべてを変換

    // 実数入力用のストライド計算
    pocketfft::stride_t stride_real = {
        static_cast<ptrdiff_t>(width * height * sizeof(float)),  // z方向
        static_cast<ptrdiff_t>(width * sizeof(float)),           // y方向
        static_cast<ptrdiff_t>(sizeof(float))                    // x方向
    };

    // 複素数出力用のストライド計算
    pocketfft::stride_t stride_complex = {
        static_cast<ptrdiff_t>(complex_width * height * sizeof(std::complex<double>)),
        static_cast<ptrdiff_t>(complex_width * sizeof(std::complex<double>)),
        static_cast<ptrdiff_t>(sizeof(std::complex<double>))
    };

    // FFT実行
    // NOTE: pocketfft::r2c は実数->複素数変換を行う
    pocketfft::r2c(
        shape,                              // 入力形状
        stride_real,                        // 実数入力のストライド
        stride_complex,                     // 複素数出力のストライド
        axes,                              // 変換する軸
        pocketfft::FORWARD,                // 変換方向
        input.getData(),                   // 入力データ
        reinterpret_cast<std::complex<double>*>(output.data()), // 出力バッファ
        1.0                                // スケーリング係数
    );
}

void ConvolutionManipulator::ifft_c2r(const Complex3DArray& input, ImageND& output) {
    // 入力の複素配列サイズを取得
    const std::size_t complex_width = input.nx();
    const std::size_t height = input.ny();
    const std::size_t depth = input.nz();
    
    // 実数出力のwidth計算 ((complex_width - 1) * 2)
    const std::size_t real_width = (complex_width - 1) * 2;
    
    // 出力ImageNDのリサイズ
    output = ImageND(real_width, height, depth);
    
    // pocketfft用のパラメータ設定
    pocketfft::shape_t shape = { 
        static_cast<size_t>(depth),
        static_cast<size_t>(height), 
        static_cast<size_t>(real_width)
    };
    pocketfft::shape_t axes = { 0, 1, 2 };

    // 複素数入力用のストライド計算
    pocketfft::stride_t stride_complex = {
        static_cast<ptrdiff_t>(complex_width * height * sizeof(std::complex<double>)),
        static_cast<ptrdiff_t>(complex_width * sizeof(std::complex<double>)),
        static_cast<ptrdiff_t>(sizeof(std::complex<double>))
    };

    // 実数出力用のストライド計算
    pocketfft::stride_t stride_real = {
        static_cast<ptrdiff_t>(real_width * height * sizeof(float)),
        static_cast<ptrdiff_t>(real_width * sizeof(float)),
        static_cast<ptrdiff_t>(sizeof(float))
    };

    // IFFT実行
    pocketfft::c2r(
        shape,                              // 形状
        stride_complex,                     // 複素数入力のストライド
        stride_real,                        // 実数出力のストライド
        axes,                              // 変換する軸
        pocketfft::BACKWARD,               // 変換方向（逆変換）
        reinterpret_cast<const std::complex<double>*>(input.data()), // 入力データ
        output.getData(),                  // 出力バッファ
        1.0 / (real_width * height * depth) // 正規化係数
    );
}