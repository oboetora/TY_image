#pragma once
#include <cstddef>   // for std::size_t
#include <vector>
class ImageND {
public:
    int width;
    int height;
    int depth;   // 2Dならdepth = 1
    float* data;

    // コンストラクタ
    ImageND(int w, int h, int d = 1);

    // デストラクタ
    ~ImageND();

    // コピーコンストラクタ
    ImageND(const ImageND& other);

    // コピー代入
    ImageND& operator=(const ImageND& other);

    // ムーブコンストラクタ
    ImageND(ImageND&& other) noexcept;

    // ムーブ代入
    ImageND& operator=(ImageND&& other) noexcept;

    // 値への参照取得（境界チェックあり）
    float& at(int x, int y, int z = 0);
    const float& at(int x, int y, int z = 0) const;

    ImageND crop(int x0, int y0, int z0, int cropped_width, int cropped_height, int cropped_depth);

    double getAverage() const;

    std::vector< double> getAverageProfile();

    // 全要素をゼロクリア
    void clear();

    // 総ピクセル数
    size_t size() const;

    //複数枚画像の平均化
    static ImageND getAverageImage(const std::vector<ImageND>& images);
};