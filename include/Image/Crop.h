#pragma once 

#include "Image/ImageND.h"

//画像の切り出し、ゼロパディング
ImageND crop(const ImageND & input, int x0, int y0, int z0, int cropped_width, int cropped_height, int cropped_depth) {
    ImageND cropped(cropped_width, cropped_height, cropped_depth);
    for (int z = 0; z < cropped_depth; ++z) {
        for (int y = 0; y < cropped_height; ++y) {
            for (int x = 0; x < cropped_width; ++x) {
                // 入力画像の境界チェック
                float tmp = 0.0f;
                if (x + x0 < 0 || x + x0 >= input.width ||
                    y + y0 < 0 || y + y0 >= input.height ||
                    z + z0 < 0 || z + z0 >= input.depth) {
                        tmp = 0.0f; // 範囲外はゼロクリア
                }else{
                    // 入力画像からクロップ
                    tmp = input.at(x + x0, y + y0, z + z0);
                }
                cropped.at(x, y, z) = tmp;
            }
        }
    }
    return cropped;
}

void cropInPlace(const ImageND& input,
                 ImageND& output, // 出力用バッファを外部で確保
                 int x0, int y0, int z0)
{
    // output はあらかじめ (cropped_width, cropped_height, cropped_depth) で初期化済み
    for (int z = 0; z < output.depth; ++z) {
        for (int y = 0; y < output.height; ++y) {
            for (int x = 0; x < output.width; ++x) {
                float tmp = 0.0f;
                int xi = x + x0;
                int yi = y + y0;
                int zi = z + z0;
                if (xi >= 0 && xi < input.width &&
                    yi >= 0 && yi < input.height &&
                    zi >= 0 && zi < input.depth)
                {
                    tmp = input.at(xi, yi, zi);
                }
                output.at(x, y, z) = tmp;
            }
        }
    }
}

void flipInX(ImageND& img){
    for(int z = 0; z < img.depth; z++){
        for(int y = 0;y < img.height; y++){
            for(int x = 0;x < img.width/2; x++){
                int antix = img.width - x - 1;
                float tmpdata = img.at(x,y,z);
                img.at(x,y,z) = img.at(antix, y, z);
                img.at(antix,y,z) = tmpdata;
            }
        }
    }
}

void flipInY(ImageND& img) {
    int W = img.width;
    int H = img.height;
    int D = img.depth;

    for(int z = 0; z < D; z++){
        for(int y = 0; y < H/2; y++){
            int antiy = H - y - 1;

            // 行頭ポインタを取得して高速化
            float* row1 = &img.data[(size_t)z * W * H + y * W];
            float* row2 = &img.data[(size_t)z * W * H + antiy * W];

            for(int x = 0; x < W; x++){
                std::swap(row1[x], row2[x]);
            }
        }
    }
}


void shift(ImageND& img, int dx, int dy, int dz) {
    ImageND shifted(img.width, img.height, img.depth);
    for (int z = 0; z < img.depth; ++z) {
        for (int y = 0; y < img.height; ++y) {
            for (int x = 0; x < img.width; ++x) {
                int newX = x + dx;
                int newY = y + dy;
                int newZ = z + dz;

                //範囲外は反対側に折り返す
                int wrappedX = (newX + img.width) % img.width;
                int wrappedY = (newY + img.height) % img.height;
                int wrappedZ = (newZ + img.depth) % img.depth;
                shifted.at(wrappedX, wrappedY, wrappedZ) = img.at(x, y, z);
                
            }
        }
    }
    img = std::move(shifted);
}

void shift(ImageND& img, float dx, float dy, float dz) {
    ImageND shifted(img.width, img.height, img.depth);

    for (int z = 0; z < img.depth; ++z) {
        for (int y = 0; y < img.height; ++y) {
            for (int x = 0; x < img.width; ++x) {

                // 元の座標 (逆変換で取得)
                float srcX = x - dx;
                float srcY = y - dy;
                float srcZ = z - dz;

                // 折り返し処理
                srcX = fmod(srcX + img.width, img.width);
                srcY = fmod(srcY + img.height, img.height);
                srcZ = fmod(srcZ + img.depth, img.depth);

                // 最近傍の整数インデックス
                int x0 = static_cast<int>(floor(srcX));
                int y0 = static_cast<int>(floor(srcY));
                int z0 = static_cast<int>(floor(srcZ));

                int x1 = (x0 + 1) % img.width;
                int y1 = (y0 + 1) % img.height;
                int z1 = (z0 + 1) % img.depth;

                // 小数部分
                float fx = srcX - x0;
                float fy = srcY - y0;
                float fz = srcZ - z0;

                // trilinear interpolation
                float c000 = img.at(x0, y0, z0);
                float c100 = img.at(x1, y0, z0);
                float c010 = img.at(x0, y1, z0);
                float c110 = img.at(x1, y1, z0);
                float c001 = img.at(x0, y0, z1);
                float c101 = img.at(x1, y0, z1);
                float c011 = img.at(x0, y1, z1);
                float c111 = img.at(x1, y1, z1);

                float c00 = c000 * (1 - fx) + c100 * fx;
                float c01 = c001 * (1 - fx) + c101 * fx;
                float c10 = c010 * (1 - fx) + c110 * fx;
                float c11 = c011 * (1 - fx) + c111 * fx;

                float c0 = c00 * (1 - fy) + c10 * fy;
                float c1 = c01 * (1 - fy) + c11 * fy;

                float c = c0 * (1 - fz) + c1 * fz;

                shifted.at(x, y, z) = c;
            }
        }
    }

    img = std::move(shifted);
}
