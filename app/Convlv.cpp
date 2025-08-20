#include "Image/ImageND.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"


int main(int argc, char* argv[] ){
    std::unordered_map<std::string, std::string> config;
    std::string defaultConfigFile = "config.txt";

    // cxxopts
    cxxopts::Options options("ClusterTool", "Clustering 3D image data with configuration support");

    options.add_options()
        ("i,input", "Input directory", cxxopts::value<std::string>())
        ("o,output", "Output directory", cxxopts::value<std::string>())
        ("width", "Image width", cxxopts::value<int>())
        ("height", "Image height", cxxopts::value<int>())
        ("depth", "Image depth", cxxopts::value<int>())
        ("c,config", "Config file", cxxopts::value<std::string>()->default_value(defaultConfigFile))
        ("save-config", "Save configuration to file")
        ("h,help", "Show help");

    auto result = options.parse(argc, argv);

    if (result.count("help")) {
        std::cout << options.help() << std::endl;
        return 0;
    }

    // 設定ファイルの読み込み
    std::string configFile = result["config"].as<std::string>();
    config = loadConfig(configFile);

    // 辞書から取得（なければデフォルト）
    auto getOr = [&](const std::string& key, const std::string& def) -> std::string {
        return config.count(key) ? config[key] : def;
    };

    // 設定の初期化（設定ファイル or デフォルト）
    std::string inputDir  = getOr("input", "");
    std::string outputDir = getOr("output", inputDir + "NewLib/");
    int width   = std::stoi(getOr("width", "640"));
    int height  = std::stoi(getOr("height", "512"));
    int depth   = std::stoi(getOr("depth", "572"));

    // コマンドライン引数で上書き
    if (result.count("input")) inputDir = result["input"].as<std::string>();
    if (result.count("output")) outputDir = result["output"].as<std::string>();
    if (result.count("width")) width = result["width"].as<int>();
    if (result.count("height")) height = result["height"].as<int>();
    if (result.count("depth")) depth = result["depth"].as<int>();

    // ディレクトリの作成
    if (!makeDirectory(outputDir)) {
        std::cerr << "[ERROR] Output directory creation failed.\n";
        return 1;
    }

    // 設定の保存
    if (result.count("save-config")) {
        std::unordered_map<std::string, std::string> toSave = {
            {"input", inputDir},
            {"output", outputDir},
            {"width", std::to_string(width)},
            {"height", std::to_string(height)},
            {"depth", std::to_string(depth)},
            {"xpitch", std::to_string(xpitch)},
            {"ypitch", std::to_string(ypitch)},
            {"zpitch", std::to_string(zpitch)}
        };
        saveConfig(configFile, toSave);
        std::cout << "[INFO] Configuration saved to " << configFile << std::endl;
    }

    // 確認出力
    std::cout << "[INFO] Input  Dir: " << inputDir << "\n";
    std::cout << "[INFO] Output Dir: " << outputDir << "\n";
    std::cout << "[INFO] Size       : " << width << " x " << height << " x " << depth << "\n";
    std::cout << "[INFO] Pitches    : " << xpitch << ", " << ypitch << ", " << zpitch << "\n";


    //使用するカーネル
    int kernelwidth = 64;
    int kernelheight = 64;
    int kerneldepth = 128;
    
}