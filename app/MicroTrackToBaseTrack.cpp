#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"

#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"

#include "SurfaceDetection/SurfaceDetection.h"
#include "ClusterToPointCloud/ClusterToPointCloud.h"    

#include "PointCloud/PointCloud.h"

#include "Track/Track.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <cxxopts.hpp>
#include "utility.h"
#include "Config.h"

struct StageRec {
    std::string time;
    int id;
    float x;
    float y;
    float z;
};


StageRec GetStageReco(const std::string& filename, int targetID);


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


int main(int argc, char* argv[]) {
    // 初期設定
    std::unordered_map<std::string, std::string> config;
    std::string defaultConfigFile = "config.txt";

    // cxxopts
    cxxopts::Options options("ClusterToTrack", "Convert clusters to tracks with configuration");

    options.add_options()
        ("i,input", "Input directory", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>())
        ("c,config", "Config file", cxxopts::value<std::string>()->default_value(defaultConfigFile))
        ("s,stagefilepath", "Stage file path", cxxopts::value<std::string>())
        ("save-config", "Save configuration to file")
        ("view, numberofview", "Number of view", cxxopts::value<int>())
        ("h,help", "Show help");

    auto result = options.parse(argc, argv);

    if (result.count("help")) {
        std::cout << options.help() << std::endl;
        return 0;
    }

    // 設定ファイルの読み込み
    std::string configFile = result["config"].as<std::string>();
    config = loadConfig(configFile);

    auto getOr = [&](const std::string& key, const std::string& def) -> std::string {
        return config.count(key) ? config[key] : def;
    };

    // 初期化
    std::string inputDir = getOr("input", "");
    std::string outputDir = getOr("output", inputDir + "/NewLib");
    int nview = 0;

    // コマンドライン引数で上書き
    if (result.count("input")) inputDir = result["input"].as<std::string>();
    if (result.count("output")) outputDir = result["output"].as<std::string>();
    if(result.count("view")) nview = result["numberofview"].as<int>();


    std::string stagefilepath = inputDir ;
    if(result.count("stagefilepath")) stagefilepath = result["stagefilepath"].as<std::string>();

    StageRec stg = GetStageReco(stagefilepath+ std::string("\\StageLog.csv"), nview);
    float globalxoffset = stg.x;
    float globalyoffset = stg.y;

    std::cout << "NVIEW: " << nview << ", offset: " << globalxoffset << " " << globalyoffset << std::endl;

    if (!makeDirectory(outputDir)) {
        std::cerr << "[ERROR] Failed to create output directory." << std::endl;
        return 1;
    }

    if (result.count("save-config")) {
        std::unordered_map<std::string, std::string> toSave = {
            {"input", inputDir},
            {"output", outputDir},
        };
        saveConfig(configFile, toSave);
        std::cout << "[INFO] Configuration saved to " << configFile << std::endl;
    }

    std::cout << "[INFO] Input Dir  : " << inputDir << std::endl;
    std::cout << "[INFO] Output Dir : " << outputDir << std::endl;

    std::vector<MicroTrack> loadedTopTracks = loadMicroTracks(inputDir + "\\topMT.root");
    std::vector<MicroTrack> loadedBottomTracks = loadMicroTracks(inputDir + "\\bottomMT.root");
    std::cout << "Loaded top tracks size: " << loadedTopTracks.size() << std::endl;
    std::cout << "Loaded bottom tracks size: " << loadedBottomTracks.size() << std::endl;

    std::string surfaceFile = inputDir + "/surfaces.txt";
    auto surfaces = loadSurfaceData(surfaceFile);

    float topMin = surfaces["TopSurfaceMin"];
    float topMax = surfaces["TopSurfaceMax"];
    float bottomMin = surfaces["BottomSurfaceMin"];
    float bottomMax = surfaces["BottomSurfaceMax"];
    float topThickness = surfaces["TopLayerThickness"];
    float bottomThickness = surfaces["BottomLayerThickness"];

    std::cout << topMin << " " << topMax << " " << bottomMin << " " << bottomMax << std::endl;

    std::cout << "[INFO] Read from file:\n";
    std::cout << "  Top surface: " << topMin << " - " << topMax << " (" << topThickness << " um)\n";
    std::cout << "  Bottom surface: " << bottomMin << " - " << bottomMax << " (" << bottomThickness << " um)\n";


    //ベーストラックを構築
    std::vector<BaseTrack> baseTracks;

    float topBorder = topMax;
    float bottomBorder = bottomMin;
    float baseThickness = bottomBorder - topBorder;

    float topthick = std::fabs(topMin - topMax);
    float bottomthick = std::fabs(bottomMin - bottomMax);

    std::cout << "[INFO] Base thickness: " << baseThickness << " um" << std::endl;

    //再フィット
    // Refit(loadedTopTracks, topBorder);
    // Refit(loadedBottomTracks, bottomBorder);
    // Refit_LocalZPeak(loadedTopTracks);
    // Refit_LocalZPeak(loadedBottomTracks);



    YoshimotoParams params;
    BaseTrackBuilder builder(5, params, 0.0f);
    baseTracks = builder.build_universal(loadedTopTracks, loadedBottomTracks, topBorder, bottomBorder, topthick, bottomthick);
    std::cout << "Base tracks size: " << baseTracks.size() << std::endl;

    //ゴーストリジェクション
    int rejected = 0;
    std::vector<BaseTrack> filteredBaseTracks; // 名前を修正
    std::vector<int> rejected_iterator;

    for (int i = 0; i < baseTracks.size(); i++) {
        auto it = std::find(rejected_iterator.begin(), rejected_iterator.end(), i);
        if (it != rejected_iterator.end()) continue;

        for (int j = i + 1; j < baseTracks.size(); j++) {
            auto it2 = std::find(rejected_iterator.begin(), rejected_iterator.end(), j);
            if (it2 != rejected_iterator.end()) continue;

            BaseTrack& bt1 = baseTracks[i];  // 参照を使用
            BaseTrack& bt2 = baseTracks[j];  // 参照を使用

            double x11 = static_cast<double>(bt1.getPoint1().x);
            double x21 = static_cast<double>(bt2.getPoint1().x);
            double y11 = static_cast<double>(bt1.getPoint1().y);
            double y21 = static_cast<double>(bt2.getPoint1().y);

            double x12 = static_cast<double>(bt1.getPoint2().x);
            double x22 = static_cast<double>(bt2.getPoint2().x);
            double y12 = static_cast<double>(bt1.getPoint2().y);
            double y22 = static_cast<double>(bt2.getPoint2().y);

            double dx1 = x11 - x21;
            double dx2 = x12 - x22;
            double dy1 = y11 - y21;
            double dy2 = y12 - y22;

            double dr1 = std::sqrt(dx1 * dx1 + dy1 * dy1);
            double dr2 = std::sqrt(dx2 * dx2 + dy2 * dy2);

            if (dr1 < 0.0001 || dr2 < 0.0001) {
                int ph1 = bt1.getTopMicroTrack().getPoints().size() + bt1.getBottomMicroTrack().getPoints().size();
                int ph2 = bt2.getTopMicroTrack().getPoints().size() + bt2.getBottomMicroTrack().getPoints().size();

                if (ph1 >= ph2) {
                    rejected_iterator.push_back(j); // bt2 を reject
                } else {
                    rejected_iterator.push_back(i); // bt1 を reject
                }
                 rejected++;
            }
        }
    }

    //生き残ったtrackをfilteredBaseTracksに入れる
    for (int i = 0; i < baseTracks.size(); i++) {
        auto it = std::find(rejected_iterator.begin(), rejected_iterator.end(), i);
        if (it == rejected_iterator.end()) {
            baseTracks[i].setviewid(nview);
            filteredBaseTracks.push_back(baseTracks[i]);
        }
    }

    std::cout << "Ghost rejection done, " << rejected << " tracks were rejected!" << std::endl;
    baseTracks = filteredBaseTracks;  // baseTracks を生き残ったトラックで更新

    // ベーストラックを保存
    std::string baseTrackFilename = outputDir + "\\baseTracks.root";
    saveBaseTracksToNtuple(baseTracks, baseTrackFilename, globalxoffset, globalyoffset);
    std::cout << "Base tracks saved to: " << baseTrackFilename << std::endl;

}



StageRec GetStageReco(const std::string& filename, int targetID) {
    std::ifstream file(filename);
    StageRec record;

    if (!file.is_open()) {
        std::cerr << "Error: failed to open " << filename << std::endl;
        return record;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        if (line.empty()) continue;

        // 最初の2行（ヘッダ行）はスキップ
        if (lineNum <= 2) continue;

        std::stringstream ss(line);
        std::string timeStr, idStr, xStr, yStr, zStr;

        // CSVをカンマで分割
        if (!std::getline(ss, timeStr, ',')) continue;
        if (!std::getline(ss, idStr, ',')) continue;
        if (!std::getline(ss, xStr, ',')) continue;
        if (!std::getline(ss, yStr, ',')) continue;
        if (!std::getline(ss, zStr, ',')) continue;

        int id = std::stoi(idStr);
        if (id == targetID) {
            
            record.time = timeStr;
            record.id = id;
            record.x = std::stod(xStr);
            record.y = std::stod(yStr);
            record.z = std::stod(zStr);
            return record;  // 見つかったら即return
        }
    }

    // 見つからなかった場合
    return record;
}