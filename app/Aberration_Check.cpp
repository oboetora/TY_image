#include "cxxopts.hpp"
#include "utility.h"
#include "Config.h"
#include "function.h"

#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/RawIOFast.h"
#include "Image/Crop.h"

#include "Image/BasicProcessing.h"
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

#include "FFT/CudaPhaseOnlyCorrection.h"

#include "NR3/NRMatrix.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>
#include <numeric>
#include <span>
#include <cmath>


#include "TH1F.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TTree.h"
#include "TArrow.h"

// #define Debug

#define TIMER

#define IMAGEPROCESSED

std::string inputDir = "G:\\aberration\\data\\DsTau2023M6\\SingleGrain\\smaple1";
std::string calibrationDir = "C:\\Scanning\\Calibration\\10bit\\FFC\\";
int width = 1280;
int height = 1024;
int depth = 600;

float xpitch = 0.27f;
float ypitch = 0.27f;
float zpitch = 0.1f;

int tarpixx = 33 + 4;
int tarpixy = 25 + 4;


int nviewx = 7;//行
int nviewy = 6;//列。６行７列
int nview = nviewx * nviewy;

int cw = 30;
int ch = 30;
int cd = depth;

int ndata = 10;

struct StageRec {
    std::string time;
    int id;
    float x;
    float y;
    float z;
};

StageRec GetStageReco(const std::string& filename, int targetID);

float getMedian(ImageND& input, voxel center);
ImageND downsample3D(const ImageND& input, double scaleX, double scaleY, double scaleZ);

int main(int argc, char* argv[]) {
    float xmin = 0, ymin = 0, xmax = 50*nviewx, ymax = 50*nviewy;
    Timer timer;
    TH2F* txhist = new TH2F("txhist",";x(um);y(um);tx",nviewx,0,50*nviewx,nviewy,0,50*nviewy);
    TH2F* tyhist = new TH2F("tyhist",";x(um);y(um);ty",nviewx,0,50*nviewx,nviewy,0,50*nviewy);
    TH2F* arrowframe = new TH2F("arrowframe",";x(um);y(um);",nviewx,0,50*nviewx,nviewy,0,50*nviewy);
    TH2F* zhist = new TH2F("zhist",";x(um);y(um);z",nviewx,0,50*nviewx,nviewy,0,50*nviewy);
    TCanvas* arrowcanvas = new TCanvas("arrowcanvas","arrowcanvas",300,300,500,600);
    arrowframe->Draw("AXIS");
#ifndef IMAGEPROCESSED
    //最初のViewでの注目する粒子の位置を与える
    float tarx = tarpixx * xpitch;
    float tary = tarpixy * ypitch;

    //注目する粒子周辺を切り抜く準備
    int x0 = (tarpixx - cw / 2);
    int y0 = (tarpixy - ch / 2);
    int z0 = 0;

    ImageND gain(width,height, 1);
    loadImageAutoFast(calibrationDir + "\\gain.raw", gain, 32, false);
    ImageND offset(width ,height, 1);
    loadImageAutoFast(calibrationDir + "\\offset.raw", offset, 32, false);
    flipInY(gain);
    flipInY(offset);

    float offsetx = 0.0f;
    float offsety = 0.0f;
    StageRec stagerecord = GetStageReco(inputDir + "\\StageLog.csv", 1);
    offsetx = stagerecord.x;
    offsety = stagerecord.y;

    CUImageND deviceImage(width/2,height/2,depth/2);
    CUImageND deviceImage_prev(width/2,height/2,depth/2);
    CudaPhaseOnlyCorrection POC(width/2,height/2,depth/2);

    ImageND img_cropped_for_POC(width/2,height/2,depth/2);
    ImageND img_cropped_for_POC_Vertical(width/2,height/2,depth/2);

    float dpixx = 0;
    float dpixy = 0;//この２つは一つ左の画像に対するずれ

    float dpixx_leftestline = 0;
    float dpixy_leftestline = 0;//これは一つ上（最左列の）に対するずれ。蓄積していく

    float localpixx0 = 0;
    float localpixy0 = 0;

    StageLogger stglogger(inputDir + "\\ViewPosInfo.csv");
#endif //IMAGEPROCESSED

    for(int i =0;i < nview;i+=1){
        std::cout << "Processing view No." << i << "/" << nview << std::endl;
        //ディレクトリを設定
        std::string inputDir_view = inputDir + "\\" + std::to_string(i);

#ifndef IMAGEPROCESSED
        //各Viewを下処理し平均画像にする
        std::vector< ImageND> all_images(ndata, ImageND(cw, ch, cd));
        point shift_byPOC{0,0,0,0,0};

        for(int j = 0; j < ndata; j++){
            //ローカルディレクトリを設定
            std::string inputDir_view_local = inputDir_view + "\\" + std::to_string(j);

            //画像読み込み
            ImageND img(width,height,depth);

            loadImageAutoFast(inputDir_view_local, img, 10, true);

            //フリップ
            flipInY(img);
            #ifdef Debug
            std::string debug_flip_dir = inputDir_view_local + "\\flipped";
            makeDirectory(debug_flip_dir);
            saveImageAuto(debug_flip_dir, img, 32, true);
            #endif


            //画像の移動量を位相相関法で取得
            if(j == 0){
                cropInPlace(img,img_cropped_for_POC, width/4,height/4,depth/4);

                if(i == 0){
                    deviceImage.copyToDevice(&img_cropped_for_POC);
                    cropInPlace(img,img_cropped_for_POC_Vertical, width/4,height/4,depth/4);

                }else if(i != 0 && i % nviewx != 0){//viewごとのdataidが0 かつ 最初のview出ない かつ　折り返しではない
                    ImageND previmg(width/2,height/2,depth/2);
                    deviceImage.copyToHost(&previmg);//一度前回の画像データを取り出す
                    deviceImage.copyToDevice(&img_cropped_for_POC);//新しい画像データをコピー
                    deviceImage_prev.copyToDevice(&previmg);//取り出した前回のデータを再度別のデバイスメモリへ
                    Release(previmg);
                    shift_byPOC=POC.POC(deviceImage,deviceImage_prev);
                    std::cout << shift_byPOC.x << " " << shift_byPOC.y << " " << shift_byPOC.z << std::endl;
                    dpixx += shift_byPOC.x;
                    dpixy += shift_byPOC.y;

                }else if(i != 0 && i % nviewx == 0){//viewごとのdataidが0 かつ 最初のview出ない かつ　折り返し
                    deviceImage.copyToDevice(&img_cropped_for_POC);//新しい画像データをコピー
                    deviceImage_prev.copyToDevice(&img_cropped_for_POC_Vertical);//取り出した前回のデータを再度別のデバイスメモリへ
                    shift_byPOC=POC.POC(deviceImage,deviceImage_prev);
                    std::cout << shift_byPOC.x << " " << shift_byPOC.y << " " << shift_byPOC.z << std::endl;
                    deviceImage.copyToHost(&img_cropped_for_POC_Vertical);
                    dpixx = 0;
                    dpixy = 0;
                    dpixx_leftestline += shift_byPOC.x;
                    dpixy_leftestline += shift_byPOC.y;
                }

                localpixx0 = static_cast<float>(x0) + dpixx + dpixx_leftestline;
                localpixy0 = static_cast<float>(y0) + dpixy + dpixy_leftestline;
                std::cout << localpixx0 << "  " << localpixy0 << std::endl;
                stglogger.Log(i, 
                            dpixx + dpixx_leftestline + static_cast<float>(tarpixx),
                            dpixy + dpixy_leftestline + static_cast<float>(tarpixy),
                            0.0);
            }
            
            //切り抜き
            ImageND localimg(cw, ch, cd);
            cropInPlace(img, localimg, static_cast<int>(localpixx0), static_cast<int>(localpixy0), 0);

            #ifdef Debug
            std::string debug_cropped_dir = inputDir_view_local + "\\cropped";
            makeDirectory(debug_cropped_dir);
            saveImageAuto(debug_cropped_dir, localimg, 32, true);
            #endif

            Release(img);

            //FFC
            ImageND localgain = crop(gain, localpixx0, localpixy0, 0, cw, ch, 1);
            ImageND localoffset = crop(offset, localpixx0, localpixy0, 0, cw, ch, 1);
            std::string localgain_path = inputDir_view_local + "\\local_gain.raw";
            std::string localoffset_path = inputDir_view_local + "\\local_offset.raw";
            saveImageAuto(localgain_path, localgain, 32, false);
            saveImageAuto(localoffset_path, localoffset, 32, false);

        #pragma omp parallel for
            for(int k = 0;k < localimg.depth; ++k){
                ImageND slice(localimg.width, localimg.height, 1);
                cropInPlace(localimg, slice, 0,0,k);
                apply_linear_ffc(slice, localgain_path, localoffset_path);
                int imgsize = localimg.width*localimg.height;
                std::memcpy(localimg.data+imgsize*k,slice.data,imgsize*sizeof(float));
                Release(slice);
            }

            zaxis_shading_correction(localimg);
            all_images[j] = localimg;
        }
        
        //平均画像にする
        ImageND averageImage(all_images[0].width, all_images[0].height, all_images[0].depth);
        averageImage = ImageND::getAverageImage(all_images);

        //インバート
        invert(averageImage);

        //背景除去
        BackgroundClear(averageImage);

        //保存
        std::string outputDir_view = inputDir_view + "\\Average";
        makeDirectory(outputDir_view);
        saveImageAuto(outputDir_view, averageImage,32,false);
#endif //IMAGEPROCESSED
        
#ifdef IMAGEPROCESSED
        //保存したクラスターのロード
        std::string inputDir_ProcessedImage = inputDir_view + "\\Average";
        ImageND averageImage(cw,ch,cd);
        loadImageAutoFast(inputDir_ProcessedImage, averageImage, 32, true);
#endif //IMAGEPROCESSED
        std::vector< Cluster> allclst = Clustering(averageImage, 0.01, CLST_DFS);
        auto surface = SurfaceDetection(allclst, depth, 0.1, 10, 4, inputDir_ProcessedImage+"\\surface.png", inputDir_ProcessedImage+"\\surface.root", SurfaceDetection_ClusterDistribution);

        //程よく画像をカット
        ImageND croppedAverageImage(20,15,300);
        cropInPlace(averageImage, croppedAverageImage, 5,5,200);
        std::string outputDir_PSF = inputDir_ProcessedImage + "\\cropped";
        // makeDirectory(outputDir_PSF);
        // saveImageAuto(outputDir_PSF, croppedAverageImage, 32, false);
        
        //クラスタリング
        std::vector< Cluster> clst = Clustering(croppedAverageImage, 0.01, CLST_DFS);
        SaveClusters(clst, outputDir_PSF+"\\cluster.clst");
        
        //よきものを抽出
        int nclst = 0;
        while((clst[nclst].getSize() < 100 || 3000 < clst[nclst].getSize()) && (nclst < clst.size())){
            nclst++;
        }
        std::cout << "PSF in view " << i << " is cluster no." << nclst << ", size: " << clst[nclst].getSize() << std::endl;        
        
        point cog = clst[nclst].getCOG();
        std::vector< Cluster> goodclst(1, clst[nclst]);

        //Z方向スライス点群にしてその傾きを導出
        ClusterToPointCloud converter(xpitch, ypitch, zpitch, 1,1,1);
        PointCloud pcl = converter.convertToPointCloudByZSliceCentroid(goodclst);
        
        Track fittedLine = Fit("Linear", pcl.getPoints());
        std::cout << "height = " << cog.z*zpitch << ", tx = " << fittedLine.getTx() << ", ty = " << fittedLine.getTy() << std::endl;

        StageRec viewpos = GetStageReco(inputDir + "\\ViewPosInfo.csv", i);
        int nbinx = i % nviewx + 1;
        int nbiny = i / nviewy + 1;
        txhist->Fill(viewpos.x*xpitch, viewpos.y*ypitch, fittedLine.getTx());
        tyhist->Fill(viewpos.x*xpitch, viewpos.y*ypitch, fittedLine.getTy());
        zhist->Fill(viewpos.x*xpitch, viewpos.y*ypitch, cog.z*zpitch);

        float scale = 300.0;
        float x  = viewpos.x * xpitch;
        float y  = viewpos.y * ypitch;
        float tx = fittedLine.getTx();
        float ty = fittedLine.getTy();

        TArrow* arr = new TArrow(
            x, y,
            x + tx * scale,
            y + ty * scale,
            0.005, "->");  // 0.015 は矢印の太さ、">"は矢印スタイル

        arr->SetLineColor(kBlue);
        arr->Draw();
    }

    TFile* f = new TFile((inputDir + "\\hist.root").c_str(), "RECREATE");
    txhist->Write();
    tyhist->Write();
    zhist->Write();
    double bar_x1 = xmin + 0.05*(xmax-xmin);
    double bar_y1 = ymin - 0.06*(ymax-ymin);
    // TArrow* scaleBar = new TArrow(
    //     bar_x1, bar_y1,
    //     bar_x1 + scaleBarLength, bar_y1,
    //     0.01, "|>"
    // );
    arrowcanvas->Write();
    f->Close();

    return 0;
}


/************************************End of Main***************************/

float getMedian(ImageND& input, voxel center){
    const int radius = 4; // 9x9なので半径は4
    std::vector<float> neighborhood;
    neighborhood.reserve((2 * radius + 1) * (2 * radius + 1));
    int width = input.width;
    int height = input.height;
    int x = center.x;
    int y = center.y;
    
    for (int dy = -radius; dy <= radius; ++dy) {
        int yy = y + dy;
        if (yy < 0 || yy >= height) continue; // はみ出し処理
        for (int dx = -radius; dx <= radius; ++dx) {
            int xx = x + dx;
            if (xx < 0 || xx >= width) continue;
            neighborhood.push_back(input.data[yy * width + xx]);
        }
    }

    if (neighborhood.empty()) {
        return 0.0f; // エリアが空なら0を返す（必要に応じて処理変更）
    }

    size_t n = neighborhood.size();
    size_t mid = n / 2;
    std::nth_element(neighborhood.begin(), neighborhood.begin() + mid, neighborhood.end());
    return neighborhood[mid];
}


// 3Dダウンサンプリング関数
// scaleX, scaleY, scaleZ: 出力ボクセルサイズ / 入力ボクセルサイズ
ImageND downsample3D(const ImageND& input, double scaleX, double scaleY, double scaleZ)
{
    // 出力サイズ
    int outW = std::max(1, static_cast<int>(std::round(input.width / scaleX)));
    int outH = std::max(1, static_cast<int>(std::round(input.height / scaleY)));
    int outD = std::max(1, static_cast<int>(std::round(input.depth / scaleZ)));

    ImageND output(outW, outH, outD);
    output.clear();

    for(int z = 0; z < outD; ++z) {
        // 入力で対応する範囲
        double z_start = z * scaleZ;
        double z_end   = (z+1) * scaleZ;

        int z0 = static_cast<int>(std::floor(z_start));
        int z1 = static_cast<int>(std::ceil(z_end));

        for(int y = 0; y < outH; ++y) {
            double y_start = y * scaleY;
            double y_end   = (y+1) * scaleY;

            int y0 = static_cast<int>(std::floor(y_start));
            int y1 = static_cast<int>(std::ceil(y_end));

            for(int x = 0; x < outW; ++x) {
                double x_start = x * scaleX;
                double x_end   = (x+1) * scaleX;

                int x0 = static_cast<int>(std::floor(x_start));
                int x1 = static_cast<int>(std::ceil(x_end));

                double sum = 0.0;
                double weight_sum = 0.0;

                for(int zi = z0; zi < z1; ++zi) {
                    if(zi < 0 || zi >= input.depth) continue;
                    double wz = std::min(zi+1.0, z_end) - std::max(zi*1.0, z_start);
                    for(int yi = y0; yi < y1; ++yi) {
                        if(yi < 0 || yi >= input.height) continue;
                        double wy = std::min(yi+1.0, y_end) - std::max(yi*1.0, y_start);
                        for(int xi = x0; xi < x1; ++xi) {
                            if(xi < 0 || xi >= input.width) continue;
                            double wx = std::min(xi+1.0, x_end) - std::max(xi*1.0, x_start);

                            double w = wx * wy * wz;
                            sum += input.at(xi, yi, zi) * w;
                            weight_sum += w;
                        }
                    }
                }
                if (weight_sum > 1e-12) {
                    output.at(x, y, z) = static_cast<float>(sum / weight_sum);
                } else {
                    output.at(x, y, z) = 0.0f; // デフォルト値を設定
                }
            }
        }
    }

    return output;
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