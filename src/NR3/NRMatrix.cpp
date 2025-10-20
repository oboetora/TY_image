#include "NR3/NRMatrix.h"
#include "NR3/fourier.h"
#include "NR3/fourier_ndim.h"

// ImageND → MatDoub
MatDoub NRMatrix::imageNDToMatDoub(const ImageND& img) {
    MatDoub mat(img.height, img.width, 0.0);
    for (int y = 0; y < img.height; ++y)
        for (int x = 0; x < img.width; ++x)
            mat[y][x] = static_cast<double>(img.at(x, y, 0));
    return mat;
}

// ImageND → Mat3DDoub
Mat3DDoub NRMatrix::imageNDToMat3DDoub(const ImageND& img) {
    Mat3DDoub mat(img.depth, img.height, img.width);
    for (int z = 0; z < img.depth; ++z)
        for (int y = 0; y < img.height; ++y)
            for (int x = 0; x < img.width; ++x)
                mat[z][y][x] = img.at(x, y, z);
    return mat;
}

// MatDoub → ImageND
ImageND NRMatrix::matDoubToImageND(const MatDoub& mat) {
    int height = mat.nrows();
    int width = mat.ncols();
    ImageND img(width, height, 1);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
            img.at(x, y, 0) = static_cast<float>(mat[y][x]);
    return img;
}

// Mat3DDoub → ImageND
ImageND NRMatrix::mat3DDoubToImageND(const Mat3DDoub& mat) {
    int depth = mat.dim1();
    int height = mat.dim2();
    int width = mat.dim3();
    ImageND img(width, height, depth);
    for (int z = 0; z < depth; ++z)
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x)
                img.at(x, y, z) = static_cast<float>(mat[z][y][x]);
    return img;
}

// 2D FFT畳み込み
ImageND NRMatrix::convolve2D(const ImageND& img, const ImageND& kernel) {
    MatDoub a = imageNDToMatDoub(img);
    MatDoub b = imageNDToMatDoub(kernel);
    MatDoub out(a.nrows(), a.ncols(), 0.0);
    fft_convolve2d(a, b, out);
    return matDoubToImageND(out);
}

// 2D FFT逆畳み込み
ImageND NRMatrix::deconvolve2D(const ImageND& img, const ImageND& kernel) {
    MatDoub a = imageNDToMatDoub(img);

    MatDoub b = imageNDToMatDoub(kernel);

    MatDoub out(a.nrows(), a.ncols(), 0.0);

    fft_deconvolve2d(a, b, out);
    return matDoubToImageND(out);
}

// 3D FFT畳み込み
ImageND NRMatrix::convolve3D(const ImageND& img, const ImageND& kernel) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub b = imageNDToMat3DDoub(kernel);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_convolve3d(a, b, out);
    return mat3DDoubToImageND(out);
}

// 3D FFT逆畳み込み
ImageND NRMatrix::deconvolve3D(const ImageND& img, const ImageND& kernel, double epsilon) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub b = imageNDToMat3DDoub(kernel);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_deconvolve3d(a, b, out, epsilon);
    return mat3DDoubToImageND(out);
}

//3D FFT逆畳み込み WinnerFilter
ImageND NRMatrix::deconvolve3D_Winner(const ImageND& img, const ImageND& kernel, double epsilon, double gamma) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub b = imageNDToMat3DDoub(kernel);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_deconvolve3d_Winner(a, b, out, epsilon, gamma);
    return mat3DDoubToImageND(out);
}

ImageND NRMatrix::deconvolve3D_Winner_SNModel(const ImageND& img, const ImageND& kernel, double epsilon, std::function<float(float)> model) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub b = imageNDToMat3DDoub(kernel);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_deconvolve3d_Winner_SNModel(a, b, out, epsilon, model);
    return mat3DDoubToImageND(out);
}

ImageND NRMatrix::deconvolve3D_Winner_NoiseImage(const ImageND& img, const ImageND& kernel, double epsilon, const ImageND& noiseImage, double signalSpectol) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub b = imageNDToMat3DDoub(kernel);
    Mat3DDoub noiseImg = imageNDToMat3DDoub(noiseImage);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_deconvolve3d_Winner_NoiseImage(a, b, out, epsilon, noiseImg, signalSpectol);
    return mat3DDoubToImageND(out);
}

ImageND NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(const ImageND& img, const ImageND& kernel, double epsilon, const ImageND& noiseImage, double signalSpectol) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub b = imageNDToMat3DDoub(kernel);
    Mat3DDoub noiseImg = imageNDToMat3DDoub(noiseImage);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_deconvolve3d_Winner_NoiseImage_pocketfft(a, b, noiseImg, out, epsilon, signalSpectol);
    return mat3DDoubToImageND(out);
}

ImageND NRMatrix::deconvolve3D_Winner_NoiseImage(const ImageND& img, Mat3DDoub& FFT_kernel, double epsilon, Mat3DDoub& FFT_noiseImage, double signalSpectol){
    Mat3DDoub a = imageNDToMat3DDoub(img);
    Mat3DDoub out(a.dim1(), a.dim2(), a.dim3());
    fft_deconvolve3d_Winner_NoiseImage_FFTKernel(a, FFT_kernel, out, epsilon, FFT_noiseImage, signalSpectol);
    return mat3DDoubToImageND(out);
}

// 2D FFT
ImageND NRMatrix::fft2D(const ImageND& img) {
    MatDoub a = imageNDToMatDoub(img);
    VecDoub speq(2 * a.nrows(), 0.0); // ← VecDoubに変更
    rlft3(a, speq, 1);
    return matDoubToImageND(a);
}

// 2D IFFT
ImageND NRMatrix::ifft2D(const ImageND& spectrum) {
    MatDoub a = imageNDToMatDoub(spectrum);
    VecDoub speq(2 * a.nrows(), 0.0); // ← VecDoubに変更
    rlft3(a, speq, -1);
    int N = a.nrows() * a.ncols();
    for (int y = 0; y < a.nrows(); ++y)
        for (int x = 0; x < a.ncols(); ++x)
            a[y][x] /= N;
    return matDoubToImageND(a);
}

// 3D FFT
ImageND NRMatrix::fft3D(const ImageND& img) {
    Mat3DDoub a = imageNDToMat3DDoub(img);
    MatDoub speq(a.dim1(), 2 * a.dim2(), 0.0); // ← MatDoub(n1, 2*n2)
    rlft3(a, speq, 1);
    return mat3DDoubToImageND(a);
}

// 3D IFFT
ImageND NRMatrix::ifft3D(const ImageND& spectrum) {
    Mat3DDoub a = imageNDToMat3DDoub(spectrum);
    MatDoub speq(a.dim1(), 2 * a.dim2(), 0.0); // ← MatDoub(n1, 2*n2)
    rlft3(a, speq, -1);
    int N = a.dim1() * a.dim2() * a.dim3();
    for (int z = 0; z < a.dim1(); ++z)
        for (int y = 0; y < a.dim2(); ++y)
            for (int x = 0; x < a.dim3(); ++x)
                a[z][y][x] /= N;
    return mat3DDoubToImageND(a);
}