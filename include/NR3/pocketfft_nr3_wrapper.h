#include "nr3.h"
#include "pocketfft.h"
#include <iostream>

void pocketfft_on_mat3ddoub(Mat3DDoub &m, int direction) {
  int n1 = m.dim1();
  int n2 = m.dim2();
  int n3 = m.dim3();
  int total_size = n1 * n2 * n3;

  // データのコピー
  double *data = new double[total_size];
  int k = 0;
  for (int i = 0; i < n1; ++i) {
    for (int j = 0; j < n2; ++j) {
      for (int l = 0; l < n3; ++l) {
        data[k++] = m[i][j][l];
      }
    }
  }

  // pocketfftの準備 (1次元FFTとして扱う)
  size_t shape[] = {(size_t)total_size};
  size_t stride[] = {sizeof(double)};  // データ型に合わせる
  size_t axes[] = {0};               // 1次元FFT
  size_t forward = (direction > 0) ? 1 : 0;  // 順変換か逆変換か

  // pocketfftの実行
  pocketfft_c2c(1, shape, stride, axes, forward, data, data);

  // 結果のコピー
  k = 0;
  for (int i = 0; i < n1; ++i) {
    for (int j = 0; j < n2; ++j) {
      for (int l = 0; l < n3; ++l) {
        m[i][j][l] = data[k++];
      }
    }
  }

  // メモリ解放
  delete[] data;
}
