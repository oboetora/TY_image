#ifndef CONVOLVE_H
#define CONVOLVE_H

#include "Image/ImageND.h"  // ImageND クラスを使う場合のヘッダ

class Convolve {
public:
    Convolve();
    ~Convolve();

    // カーネルをセット
    void setKernel(const float* kerneldata, int kernelwidth, int kernelheight, int kerneldepth);

    // カーネルデータを取得（読み取り専用）
    const float* getKernel() const;

    // 畳み込みを適用
    void apply(ImageND &input);

private:
    float* m_kerneldata = nullptr;
    int m_kernelwidth = 0;
    int m_kernelheight = 0;
    int m_kerneldepth = 0;
};

#endif // CONVOLVE_H
