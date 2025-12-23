#include "cxxopts.hpp"
#include "utility.h"
#include "SimpleConfig.h"
#include "function.h"

#include "Image/BasicProcessing.h"
#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"
#include "Image/RawIOFast.h"

#include "FlatField/FlatField.h"

#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"

#include "SurfaceDetection/SurfaceDetection.h"
#include "ClusterToPointCloud/ClusterToPointCloud.h"    

#include "PointCloud/PointCloud.h"

#include "Track/Track.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"

#include "NR3/NRMatrix.h"

#include "FFT/CudaConvolutionManipulator.h"
#include "FFT/CuFFTWrapper.h"
#include "Image/CUImageND.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <unordered_map>
#include <limits> // 数値制限用
#include <filesystem> // パス操作用

#include "TH1F.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TTree.h"



inline std::unordered_map<std::string, float> loadSurfaceData(const std::string& filename) {
    std::unordered_map<std::string, float> surfaceData;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "[ERROR] Failed to open surface file: " << filename << std::endl;
        return surfaceData;
    }

    std::string line;
    while (std::getline(file, line)) {
        // コメント行スキップ
        if (line.empty() || line[0] == '#') continue;

        std::istringstream iss(line);
        std::string key;
        float value;
        if (std::getline(iss, key, ':') && iss >> value) {
            // 前後の空白除去
            key.erase(0, key.find_first_not_of(" \t"));
            key.erase(key.find_last_not_of(" \t") + 1);
            surfaceData[key] = value;
        }
    }

    return surfaceData;
}

std::string inputDir;
std::string outputDir;

int main(int argc, char* argv[]) {


    std::vector<MicroTrack> topTracks = loadMicroTracks(inputDir + "\\topMT.root");
    std::vector<MicroTrack> bottomTracks = loadMicroTracks(inputDir + "\\bottomMT.root");
    std::cout << "Top tracks size: " << topTracks.size() << std::endl;
    std::cout << "Bottom tracks size: " << bottomTracks.size() << std::endl;

    std::string surfaceFile = inputDir + "/surfaces.txt";
    auto surfaces = loadSurfaceData(surfaceFile);

    float topMin = surfaces["TopSurfaceMin"];
    float topMax = surfaces["TopSurfaceMax"];
    float bottomMin = surfaces["BottomSurfaceMin"];
    float bottomMax = surfaces["BottomSurfaceMax"];
    float topThickness = surfaces["TopLayerThickness"];
    float bottomThickness = surfaces["BottomLayerThickness"];

    //マイクロトラックのリフィット
    std::cout << "Refitting MicroTracks..." << std::endl;
    float factor = 0.01f; // 重みの係数
    Refit_weighted(topTracks, factor, topMax);
    Refit_weighted(bottomTracks, factor, bottomMin);
    // JustRefit(topTracks);
    // JustRefit(bottomTracks);
    std::cout << "Refitting complete" << std::endl;

    std::filesystem::path topTrackFilename = std::filesystem::path(outputDir) / "topMT.root";
    std::filesystem::path bottomTrackFilename = std::filesystem::path(outputDir) / "bottomMT.root";

    saveMicroTracks(topTracks, topTrackFilename.string(), xoffset, yoffset);
    saveMicroTracks(bottomTracks, bottomTrackFilename.string(), xoffset, yoffset);
    return 0;

}