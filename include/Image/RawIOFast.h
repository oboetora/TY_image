#pragma once
#include "ImageND.h" // ImageND が定義されているヘッダファイル
#include "RawIO.h"
#include <vector>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <string>
#include <fstream>
#include <cstring>
#include <omp.h>

struct ImageBuffers {
    std::vector<uint8_t> buffer8;      // 8bit画像用
    std::vector<uint16_t> buffer16;    // 10bit画像など2バイト単位画像用
    std::vector<float> buffer32;       // 32bit float画像用
    std::vector<double> buffer64;      // 64bit double画像用
    std::vector<char>    ifs_buf;
};

void Release(ImageND& img){
    delete[] img.data;
    img.data = nullptr;
    img.width = 0;
    img.height = 0;
    img.depth = 0;
}

// 画像読み込み関数（バッファ再利用版）
bool loadImageFromRawFast(const std::string& filename,
                      ImageND& image,
                      int bitDepth,
                      bool littleEndian,
                      ImageBuffers& buffers)
{
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        // std::cerr << "Failed to open file: " << filename << std::endl;
        return false;
    }

    // SSD向け大バッファ設定
    // static char ifs_buf[2*1024*1024]; // 2MB
    // file.rdbuf()->pubsetbuf(ifs_buf, sizeof(ifs_buf));

    const std::size_t IFS_BUF_SIZE = 2 * 1024 * 1024;
    buffers.ifs_buf.resize(IFS_BUF_SIZE);
    file.rdbuf()->pubsetbuf(buffers.ifs_buf.data(), buffers.ifs_buf.size());

    const size_t pixelCount = size_t(image.width) * image.height * image.depth;
    std::vector<uint8_t> tmp;

    switch (bitDepth) {
    case 8:
        tmp.resize(pixelCount);
        if (!file.read(reinterpret_cast<char*>(tmp.data()), pixelCount))
            return false;

        for (size_t i = 0; i < pixelCount; ++i) {
            image.data[i] = tmp[i] / 255.0f;
        }

        break;

    case 10:
        for (size_t i = 0; i < pixelCount; ++i) {
            uint8_t bytes[2];
            if (!file.read(reinterpret_cast<char*>(bytes), 2)) return false;
            uint16_t val = readUInt16(bytes, littleEndian) & 0x03FF;
            image.data[i] = static_cast<float>(val) / 1023.0f;
        }
        break;

    case 32:
        buffers.buffer32.resize(pixelCount);
        if (!file.read(reinterpret_cast<char*>(buffers.buffer32.data()), pixelCount * sizeof(float))) return false;
        std::memcpy(image.data, buffers.buffer32.data(), pixelCount * sizeof(float));
        break;

    case 64:
        buffers.buffer64.resize(pixelCount);
        if (!file.read(reinterpret_cast<char*>(buffers.buffer64.data()), pixelCount * sizeof(double))) return false;
        for (size_t i = 0; i < pixelCount; ++i) image.data[i] = static_cast<float>(buffers.buffer64[i]);
        break;

    default:
        std::cerr << "Unsupported bit depth: " << bitDepth << std::endl;
        return false;
    }

    return true;
}

inline bool loadImageStackFromRawFast(const std::string& baseFilename, ImageND& image, int bitDepth, bool littleEndian) {
    if (image.depth <= 0) {
        std::cerr << "Invalid image depth: " << image.depth << std::endl;
        return false;
    }
    int width = image.width;
    int height = image.height;
    const size_t frameSize = static_cast<size_t>(image.width) * image.height;
    bool Read_Failure = false;
    int Failure_index = 0;
    std::vector<ImageBuffers> bufvec;

    std::vector<ImageND*> frames(image.depth);
    for(int i = 0;i < image.depth; i++){
        frames[i] = new ImageND(width,height,1);
    }

    bufvec.resize(image.depth);    
    #pragma omp parallel for
    for (int z = 0; z < image.depth; ++z) {
        // ImageND frame(image.width, image.height, 1);

        // 安定化のためゼロ初期化

        // #pragma omp critical
        // std::cout << frame.data;

        std::string filename = makeFrameFilenameNoManip(baseFilename, z);
        if (!loadImageFromRawFast(filename, *frames[z], bitDepth, littleEndian, bufvec[z])) {
            // std::cerr << "Failed to load frame " << z << " from file: " << filename << std::endl;
        }
        int index = z * width * height;
        // フレームデータをImageNDの該当位置にコピー
        std::memcpy(image.data + index, frames[z]->data, frameSize * sizeof(float));
        Release(*frames[z]);
        delete frames[z];
    }
    
    return true;
}


inline bool loadImageAutoFast(const std::string& baseFilename, ImageND& image, int bitDepth, bool littleEndian) {
    if (image.depth == 1) {
        ImageBuffers buf;
        return loadImageFromRawFast(baseFilename, image, bitDepth, littleEndian, buf);
    } else if (image.depth > 1) {
        return loadImageStackFromRawFast(baseFilename, image, bitDepth, littleEndian);
    } else {
        std::cerr << "Invalid image depth: " << image.depth << std::endl;
        return false;
    }
}