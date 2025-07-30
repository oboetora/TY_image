#include <TChain.h>
#include <TFile.h>
#include <TTree.h>
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>  // std::setw, std::setfill

int main() {
    const std::string basePath = "G:/Scanning/D2023_M3_pl002_re_rescan/";
    const std::string treeName = "nt";  // あなたのTTree名に変更してください
    const std::string outputFileName = basePath + "NewLib/bt_all.root";

    TChain chain(treeName.c_str());

    // 0 から 99 までのファイルを追加
    for (int i = 0; i <= 99; ++i) {
        std::ostringstream oss;
        oss << basePath << i << "/NewLib/basetracks.root";
        std::string filepath = oss.str();

        chain.Add(filepath.c_str());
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
