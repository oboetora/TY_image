#include <TChain.h>
#include <TFile.h>
#include <TTree.h>
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>  // std::setw, std::setfill

int main(int argc, char* argv[]) {
    //コマンドライン引数でフォルダ名を指定
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <base_path>" << std::endl;
        return 1;
    }
    const std::string basePath = argv[1];
    if (basePath.back() != '/') {
        std::cerr << "Error: Base path must end with a '/'" << std::endl;
        return 1;
    }

    const std::string treeName = "nt";  // あなたのTTree名に変更してください
    const std::string outputFileName = basePath + "/bt_all.root";

    TChain chain(treeName.c_str());

    // 0 から 99 までのファイルを追加
    for (int i = 0; i <= 330; ++i) {
        std::ostringstream oss;
        oss << basePath << "/" << i << "/baseTracks.root";
        std::string filepath = oss.str();

        chain.Add(filepath.c_str());
        std::cout << "Added file: " << filepath << "\n";
    }

    // マージと保存
    TFile outputFile(outputFileName.c_str(), "RECREATE");
    TTree* mergedTree = chain.CloneTree(-1);  // 全エントリをコピー

    if (!mergedTree) {
        std::cerr << "TTreeのコピーに失敗しました。\n";
        return 1;
    }

    mergedTree->Write();
    outputFile.Close();

    std::cout << "マージ完了: " << outputFileName << "\n";
    return 0;
}