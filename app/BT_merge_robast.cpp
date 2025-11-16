#include <TChain.h>
#include <TFile.h>
#include <TTree.h>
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
    const std::string outputFileName = basePath + "/bt_all_calib.root";

    // 各ファイルのパスを格納するベクタ
    std::vector<std::string> calibratedFilePaths;
    std::vector< BaseTrack> calibrated_BTS_forsave;
    int expected_entries = 0;
    // 0 から 99 までのファイルを追加
    for (int i = 0; i <= 330; ++i) {
        std::ostringstream oss;
        oss << basePath << "/" << i << "/baseTracks.root";
        std::string filepath = oss.str();
        std::string calib_filepath = basePath + "/" + std::to_string(i) + "/baseTracks_calib.root";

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
            for(auto &bt : bts){
                if(std::fabs(bt.getTx() - bt.getTopMicroTrack().getTx()) < 0.03 &&
                   std::fabs(bt.getTy() - bt.getTopMicroTrack().getTy()) < 0.03 &&
                   std::fabs(bt.getTx() - bt.getBottomMicroTrack().getTx()) < 0.03 &&
                   std::fabs(bt.getTy() - bt.getBottomMicroTrack().getTy()) < 0.03 &&
                   bt.getTopMicroTrack().getPoints().size() > 5 &&
                   bt.getBottomMicroTrack().getPoints().size() > 5){
                    Point2D p = {bt.getTx(), bt.getTy()};
                    angles_for_robust_average.push_back(p);
                    basetracks_for_robust_average.push_back(bt);
                } else {
                    continue;
                }

            }
            saveBaseTracksToNtuple(basetracks_for_robust_average, basePath+"/" + std::to_string(i) +"/baseTracks_forRobustAverage.root",0,0);
            if(angles_for_robust_average.size() == 0){
                std::cerr << "Warning: No valid BaseTracks for robust average in " << filepath << ". Skipping this file." << std::endl;
            }else{
                Point2D robust_avg = robustMean2D(angles_for_robust_average);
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


    saveBaseTracksToNtuple(calibrated_BTS_forsave, outputFileName,0,0);
    
    std::cout << "マージ完了: " << outputFileName << ", expected entries = " << expected_entries << "\n";
    return 0;
}