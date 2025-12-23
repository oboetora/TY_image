#include <TChain.h>
#include <TFile.h>
#include <TTree.h>
#include <TH1D.h>
#include <TF1.h>
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <vector>

#include "Track/BaseTrack.h"
#include "Track/MicroTrack.h"

struct Point2D { double x, y; };

// 距離ロバスト平均（2次元）
Point2D robustMean2D(const std::vector<Point2D>& points) {
    int n = points.size();
    std::vector<double> sumDist(n, 0.0);

    for(int i=0; i<n; ++i){
        for(int j=0; j<n; ++j) if(i!=j){
            double dx = points[i].x - points[j].x;
            double dy = points[i].y - points[j].y;
            sumDist[i] += std::sqrt(dx*dx + dy*dy);
        }
    }

    std::vector<int> indices(n);
    for(int i=0;i<n;i++) indices[i]=i;
    std::sort(indices.begin(), indices.end(), [&](int a,int b){ return sumDist[a]<sumDist[b]; });

    int k = n/2; // 上位半分を使用
    double mx=0, my=0;
    for(int i=0;i<k;i++){
        mx += points[indices[i]].x;
        my += points[indices[i]].y;
    }
    mx/=k; my/=k;
    return {mx,my};
}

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
    const std::string outputFileName = basePath + "/bt_all_calib_gausfit.root";

    // 各ファイルのパスを格納するベクタ
    std::vector<std::string> calibratedFilePaths;
    std::vector< BaseTrack> calibrated_BTS_forsave;
    int expected_entries = 0;
    TFile f((TString) (basePath+"/localtracks.root"), "RECREATE");

    // 0 から 99 までのファイルを追加
    for (int i = 0; i <= 330; ++i) {
        std::ostringstream oss;
        oss << basePath << "/" << i << "/baseTracks.root";
        std::string filepath = oss.str();
        std::string calib_filepath = basePath + "/" + std::to_string(i) + "/baseTracks_calib_gausfit.root";

        try {
            //まずはファイルを開く
            std::vector<BaseTrack> bts = loadBaseTracksFromNtuple(filepath);
            if(bts.size() == 0){
                std::cerr << "Warning: No BaseTracks found in " << filepath << ". Skipping this file." << std::endl;
                continue;
            }
            //ロバスト平均を取る
            std::vector<Point2D> angles_for_robust_average;
            std::vector<BaseTrack> basetracks_for_robust_average;
            double fit_mean = 0.0;
            TH1D* htx = new TH1D("htx","htx",100,-0.5,0.5);
            for(auto &bt : bts){
                if(std::fabs(bt.getTopMicroTrack().getTx() - bt.getTx() - 0.002) < 0.025 &&
                   std::fabs(bt.getBottomMicroTrack().getTx() - bt.getTx() - 0.005) < 0.025 &&
                   bt.getTopMicroTrack().getPoints().size() >8 &&
                   bt.getBottomMicroTrack().getPoints().size() >8){
                    htx->Fill(bt.getTx());
                    Point2D p = {bt.getTx(), bt.getTy()};
                    angles_for_robust_average.push_back(p);
                    basetracks_for_robust_average.push_back(bt);
                } else {
                    continue;
                }
                

            }
            // TF1* fitgaus = new TF1("gaus","gaus",0.005,0.025);
            // fitgaus->SetParameters(1,0,0.0008);
            // htx->Fit("gaus","","",0.008,0.0012);
            std::cout << "fileopen" << std::endl;
            f.cd();
            htx->Write();
            // fit_mean = fitgaus->GetParameter(1);
            saveBaseTracksToNtuple(basetracks_for_robust_average, basePath+"/" + std::to_string(i) +"/baseTracks_forGaussianCalib.root",0,0);
            if(angles_for_robust_average.size() == 0){
                std::cerr << "Warning: No valid BaseTracks for robust average in " << filepath << ". Skipping this file." << std::endl;
            }else{
                Point2D robust_avg = robustMean2D(angles_for_robust_average);
                // Point2D robust_avg = {fit_mean, 0.0}; // 仮の値
                // robust_avg.y = 0.0; // Tyは0と仮定
                // robust_avg.x = fit_mean;
                std::cout << "File: " << filepath << ", Robust Average Tx: " << robust_avg.x << ", Ty: " << robust_avg.y << std::endl;
                //キャリブレーション
                std::vector<BaseTrack> calibrated_bts;
                for(const auto &bt : bts){
                    float calib_tx = bt.getTx() - robust_avg.x;
                    float calib_ty = bt.getTy() - robust_avg.y;
                    //新しいBaseTrackを作成
                    BaseTrack calibrated_bt = bt; // コピーコンストラクタで複製
                    //Track部分を更新
                    //角度平均が0になるように補正
                    point p1 = bt.getPoint1();
                    point p2 = bt.getPoint2();
                    point new_p2;
                    new_p2.x = p1.x + calib_tx * (p2.z - p1.z);
                    new_p2.y = p1.y + calib_ty * (p2.z - p1.z);
                    new_p2.z = p2.z;
                    calibrated_bt = BaseTrack(bt.getTopMicroTrack(), bt.getBottomMicroTrack(), p1, new_p2);
                    //MicroTrackも補正する
                    MicroTrack top_mt = bt.getTopMicroTrack();
                    MicroTrack bottom_mt = bt.getBottomMicroTrack();
                    float calib_topmt_tx = top_mt.getTx() - robust_avg.x;
                    float calib_topmt_ty = top_mt.getTy() - robust_avg.y;
                    float calib_bottommt_tx = bottom_mt.getTx() - robust_avg.x;
                    float calib_bottommt_ty = bottom_mt.getTy() - robust_avg.y;
                    point top_p1 = top_mt.getPoint1();
                    point top_p2 = top_mt.getPoint2();
                    point new_top_p2;
                    new_top_p2.x = top_p1.x + calib_topmt_tx * (top_p2.z - top_p1.z);
                    new_top_p2.y = top_p1.y + calib_topmt_ty * (top_p2.z - top_p1.z);
                    new_top_p2.z = top_p2.z;
                    MicroTrack new_top_mt = MicroTrack(top_p1, new_top_p2);
                    new_top_mt.points = top_mt.points; // 点列をコピー
                    calibrated_bt.setTopMicroTrack(new_top_mt);
                    point bottom_p1 = bottom_mt.getPoint1();
                    point bottom_p2 = bottom_mt.getPoint2();
                    point new_bottom_p2;
                    new_bottom_p2.x = bottom_p1.x + calib_bottommt_tx * (bottom_p2.z - bottom_p1.z);
                    new_bottom_p2.y = bottom_p1.y + calib_bottommt_ty * (bottom_p2.z - bottom_p1.z);
                    new_bottom_p2.z = bottom_p2.z;
                    MicroTrack new_bottom_mt = MicroTrack(bottom_p1, new_bottom_p2);
                    new_bottom_mt.points = bottom_mt.points; // 点列をコピー
                    calibrated_bt.setBottomMicroTrack(new_bottom_mt);
                    calibrated_bt.setviewid(i);
                    calibrated_bt.setlocalxy(bt.getlocalx(), bt.getlocaly());
                    calibrated_bt.setTopLayerBottomSurf(bt.getTopLayerBottomSurf());
                    calibrated_bt.setBottomLayerTopSurf(bt.getBottomLayerTopSurf());
                    calibrated_bt.setTopThickness(bt.getTopThickness());
                    calibrated_bt.setBottomThickness(bt.getBottomThickness());
                    calibrated_bt.setlocalaxpeak(robust_avg.x);
                    calibrated_bt.setlocalaypeak(robust_avg.y);
                    //保存用のベクターに追加
                    calibrated_bts.push_back(calibrated_bt);

                }
                //Ntupleに保存
                saveBaseTracksToNtuple(calibrated_bts, calib_filepath,0,0);
                // キャリブレーションされたファイルのパスを保存
                calibratedFilePaths.push_back(calib_filepath);
                std::cout << "calibrated entries : " << calibrated_bts.size() << ", before: " << bts.size() << std::endl;
                calibrated_BTS_forsave.insert(calibrated_BTS_forsave.end(), calibrated_bts.begin(), calibrated_bts.end());
                expected_entries += bts.size();
            }
        } catch (const std::exception& e) {
            std::cerr << "Exception caught while processing file " << filepath << ": " << e.what() << std::endl;
        }
    }

    f.Close();

    // //ゴーストリジェクション
    // int rejected = 0;
    // std::vector<BaseTrack> filteredBaseTracks; // 名前を修正
    // std::vector<int> rejected_iterator;

    // for (int i = 0; i < calibrated_BTS_forsave.size(); i++) {
    //     auto it = std::find(rejected_iterator.begin(), rejected_iterator.end(), i);
    //     if (it != rejected_iterator.end()) continue;

    //     for (int j = i + 1; j < calibrated_BTS_forsave.size(); j++) {
    //         auto it2 = std::find(rejected_iterator.begin(), rejected_iterator.end(), j);
    //         if (it2 != rejected_iterator.end()) continue;

    //         BaseTrack& bt1 = calibrated_BTS_forsave[i];  // 参照を使用
    //         BaseTrack& bt2 = calibrated_BTS_forsave[j];  // 参照を使用

    //         double x11 = static_cast<double>(bt1.getPoint1().x);
    //         double x21 = static_cast<double>(bt2.getPoint1().x);
    //         double y11 = static_cast<double>(bt1.getPoint1().y);
    //         double y21 = static_cast<double>(bt2.getPoint1().y);

    //         double x12 = static_cast<double>(bt1.getPoint2().x);
    //         double x22 = static_cast<double>(bt2.getPoint2().x);
    //         double y12 = static_cast<double>(bt1.getPoint2().y);
    //         double y22 = static_cast<double>(bt2.getPoint2().y);

    //         double dx1 = x11 - x21;
    //         double dx2 = x12 - x22;
    //         double dy1 = y11 - y21;
    //         double dy2 = y12 - y22;

    //         double dr1 = std::sqrt(dx1 * dx1 + dy1 * dy1);
    //         double dr2 = std::sqrt(dx2 * dx2 + dy2 * dy2);

    //         if (dr1 < 0.0001 || dr2 < 0.0001) {
    //             int ph1 = bt1.getTopMicroTrack().getPoints().size() + bt1.getBottomMicroTrack().getPoints().size();
    //             int ph2 = bt2.getTopMicroTrack().getPoints().size() + bt2.getBottomMicroTrack().getPoints().size();

    //             if (ph1 >= ph2) {
    //                 rejected_iterator.push_back(j); // bt2 を reject
    //             } else {
    //                 rejected_iterator.push_back(i); // bt1 を reject
    //             }
    //              rejected++;
    //         }
    //     }
    // }

    // //生き残ったtrackをfilteredBaseTracksに入れる
    // for (int i = 0; i < calibrated_BTS_forsave.size(); i++) {
    //     auto it = std::find(rejected_iterator.begin(), rejected_iterator.end(), i);
    //     if (it == rejected_iterator.end()) {
    //         filteredBaseTracks.push_back(calibrated_BTS_forsave[i]);
    //     }
    // }

    // std::cout << "Ghost rejection done, " << rejected << " tracks were rejected!" << std::endl;
    // calibrated_BTS_forsave = filteredBaseTracks;  // baseTracks を生き残ったトラックで更新

    saveBaseTracksToNtuple(calibrated_BTS_forsave, outputFileName);
    
    std::cout << "Merge complete: " << outputFileName << ", expected entries = " << expected_entries << "\n";
    return 0;
}