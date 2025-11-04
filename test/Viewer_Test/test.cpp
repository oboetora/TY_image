#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include <random>
#include <cstdio>
#include <iostream>
#include <TROOT.h>
#include <vector>
#include "Viewer/OpenGLViewer.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        cout << "Usage: ImageNDViewer <file1> <file2> ... <fileN>" << endl;
        return -1;
    }

    vector<string> filenames;
    for (int i = 1; i < argc; ++i) {
        filenames.push_back(argv[i]);
    }

    // 画像の初期パラメータ（必要に応じて変更）
    int width = 512;
    int height = 512;
    int depth = 1;

    ImageNDViewer viewer;

    if (!viewer.loadImages(filenames, width, height, depth)) {
        return -1;
    }

    viewer.run();

    return 0;
}