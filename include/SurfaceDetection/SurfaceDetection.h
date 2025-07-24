#ifndef SURFACE_DETECTION_H
#define SURFACE_DETECTION_H

#include "../Cluster/Clustering.h"
#include "../Cluster/Cluster.h"
#include "../Image/ImageND.h"

#include "ROOT/BeautyHist.h"
#include <TH1F.h>
#include <TCanvas.h>
#include <TFile.h>
#include <TTree.h>
#include <math.h>
#include <cmath>

#define SurfaceDetection_ClusterDistribution 0

//クラスター分布のZ射影を取得する
std::vector< float> GetClusterCentroidZProfile(const std::vector<Cluster>& clusters){
    std::vector< float> centroidz;
    for (int i = 0;i < clusters.size(); i++) {
        Cluster cluster = clusters[i];
        int cw = cluster.getWidth();
        int ch = cluster.getHeight();
        int cd = cluster.getDepth();
        if (cw < 3 || ch < 3 || cd < 3) continue; // remove small clusters (noise)
        point COG = cluster.getCOG();
        float z = COG.z;
        centroidz.push_back(z);
    }
    return centroidz;
}

//画像データからダイレクトに取るやつ
std::vector< float> GetClusterCentroidZProfile(const ImageND& input, int threshold) {
    std::vector< Cluster> clusters = Clustering(input, threshold);
    return GetClusterCentroidZProfile(clusters);
}

//プロファイルをスムーズにするやつ。移動平均
std::vector<float> SmoothProfile(std::vector<float>& input) {
    std::vector<float> smoothed(input.size());

    // 端点はそのまま
    smoothed[0] = input[0];
    smoothed[1] = input[1];
    smoothed[input.size() - 2] = input[input.size() - 2];
    smoothed[input.size() - 1] = input[input.size() - 1];

    // 5点移動平均フィルタ
    for (size_t i = 2; i < input.size() - 2; i++) {
        smoothed[i] = (input[i - 2] + input[i - 1] + input[i] + input[i + 1] + input[i + 2]) / 5.0;
    }

    input = smoothed;
    return smoothed;
}


//3次元クラスタリングの結果を使用した表面検出。Voxel to Micronを使いリアル座標系で出力される
std::pair<float, float> SurfaceDetection(const std::vector<Cluster>& clusters, int depth, float zpitch, int bins, int Clsutering_threshold, int ncluster_threshold, std::string outputfilename, std::string outputrootfile, int method = SurfaceDetection_ClusterDistribution) {
    std::pair<float, float> surfaces;
    
    if(method == SurfaceDetection_ClusterDistribution){
        //ここでヒストグラムの最大値をリアル座標系に変換している
        float minz = 0;
        float maxz = depth * zpitch;

        TH1F *ZProfilehistogram = new TH1F("ZProfilehistogram", "tmphist", bins, minz, maxz);

        //クラスター分布のZプロファイルを生成し、ヒストグラムに詰める
        std::vector< float> centroidz = GetClusterCentroidZProfile(clusters);
        for (int i = 0; i< centroidz.size(); i++) {
            float z = centroidz[i];
            ZProfilehistogram->Fill(z*zpitch);
        }

        //ヒストグラムに詰めたものをZProfile vectorに
        std::vector< float> ZProfile;
        ZProfile.reserve(bins);
        for(int i=0;i<ZProfilehistogram->GetNbinsX();i++){
            ZProfile.push_back(ZProfilehistogram->GetBinContent(i));
        }
        ZProfilehistogram->Delete();

        //ZProfileをスムージングし、別のヒストグラムに詰めなおす
        SmoothProfile(ZProfile);
        TH1F* SmoothedZProfileHistogram = new TH1F("SmoothedZProfileHistogram", "SmoothedZProfileHistogram", bins, minz, maxz);
        for (int i = 0; i < SmoothedZProfileHistogram->GetNbinsX(); i++) {
            SmoothedZProfileHistogram->SetBinContent(i + 1, ZProfile[i]);
        }

        //表面検出開始。まず、どちらかの表面が見つからなかった場合。
        if(SmoothedZProfileHistogram->GetBinContent(1) > ncluster_threshold || SmoothedZProfileHistogram->GetBinContent(bins) > ncluster_threshold){
            surfaces.first = 0.0;
            surfaces.second = 0.0;
            std::cerr << "Surface is not found" << std::endl;
            return surfaces;
        }

        //Zが小さい側の表面検出
        for (int i = 0; i < SmoothedZProfileHistogram->GetNbinsX(); i++) {
            int ncluster = SmoothedZProfileHistogram->GetBinContent(i);
            if (ncluster > ncluster_threshold) {
                surfaces.first = SmoothedZProfileHistogram->GetBinCenter(i);
                break;
            }
        }
        //Zが大きい側の表面検出
        for (int i = SmoothedZProfileHistogram->GetNbinsX();i > 0; i--) {
            int ncluster = SmoothedZProfileHistogram->GetBinContent(i);
            if (ncluster > ncluster_threshold) {
                surfaces.second = SmoothedZProfileHistogram->GetBinCenter(i);
                break;
            }
        }

        TCanvas *c1 = new TCanvas("c1", "c1", 800, 600);
        CustomizeTH1F_blue(SmoothedZProfileHistogram,"Z (um)", "nclusters", 0.04, 0.04);
        SmoothedZProfileHistogram->Draw("hist");
        c1->SaveAs((TString) outputfilename);
        std::string pdf = ".pdf";
        
        TFile* rootfile = new TFile((outputrootfile).c_str(), "RECREATE");
        SmoothedZProfileHistogram->Write();
        rootfile->Close();
    }


    return surfaces;
}

#endif // SURFACE_DETECTION_H