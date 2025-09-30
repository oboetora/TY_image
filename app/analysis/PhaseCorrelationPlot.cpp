#include <TCanvas.h>
#include <TH2D.h>
#include <TF2.h>
#include <TFile.h>
#include <TROOT.h>
#include <TGraph.h>
#include <TFitResultPtr.h>
#include <TFitResult.h>

#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"

int width = 512;
int height = 512;
int depth = 572;
std::string inputDirroot = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\";

TH2D *ImageNDToTH2D(const ImageND& img, int z) {
    if (z < 0 || z >= img.depth) {
        throw std::out_of_range("Depth index out of range");
    }
    TH2D* hist = new TH2D("slice", "Image Slice", img.width, 0, img.width, img.height, 0, img.height);
    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            hist->SetBinContent(x + 1, y + 1, img.at(x, y, z));
        }
    }
    return hist;
}

int main(int argc, char* argv[]){
    for(int i = 0;i < 99;i++){
        std::string inputDir = inputDirroot + std::to_string(i);
        ImageND img(width, height, depth);
        loadImageAuto(inputDir + "\\Analysis\\PhaseCorrection", img, 32, true);
        TFile* f = new TFile((inputDir + "\\Analysis\\PhaseCorrection\\crosscorr.root").c_str(), "RECREATE");
        TGraph* g_dx = new TGraph();
        TGraph* g_dy = new TGraph();
        int cwidth = img.width/8;
        int cheight = img.height/8;
        int cdepth = img.depth;
        int cx0 = (img.width - cwidth) / 2;
        int cy0 = (img.height - cheight) / 2;
        int cz0 = 0;
        img = img.crop(cx0, cy0, cz0, cwidth, cheight, cdepth);

        

        for(int i = 0;i < depth; i++){
            
            TH2D* h = ImageNDToTH2D(img, i);
            int px = 32; // おおよそのピーク位置 X
            int py = 32; // おおよそのピーク位置 Y
            int halfwin = 5; // ±5ピクセルの範囲でフィット

            int xlow = std::max(0, px-halfwin);
            int xhigh = std::min(width-1, px+halfwin);
            int ylow = std::max(0, py-halfwin);
            int yhigh = std::min(height-1, py+halfwin);

            // ガウス関数定義
            TF2* f2 = new TF2("f2",
                "[0]*exp(-((x-[1])*(x-[1])/(2*[2]*[2]) + (y-[3])*(y-[3])/(2*[4]*[4]))) + [5]",
                xlow, xhigh, ylow, yhigh);

            f2->SetParameters(1.0, px, 1.0, py, 1.0, 0.0); // [A, x0, sigma_x, y0, sigma_y, B]

            // フィット（結果取得）
            TFitResultPtr fitResult = h->Fit(f2, "RQS"); // "R"=範囲, "Q"=静かに

            double dx = 0.0, dy = 0.0;

            if(fitResult->IsValid() && fitResult->Status() == 0) {
                // フィット成功
                double x0 = f2->GetParameter(1);
                double y0 = f2->GetParameter(3);

                dx = x0 - cwidth/2.0 - 0.5;
                dy = y0 - cheight/2.0 - 0.5;

                // 異常値チェック
                if(std::fabs(dx) > 1.0e1 || std::fabs(dy) > 1.0e1) {
                    dx = 0.0;
                    dy = 0.0;
                }

                printf("Slice[%d] Peak at subpixel position: x = %.3f, y = %.3f\n", i, x0, y0);
            } else {
                // フィット失敗
                printf("Slice[%d] Fit failed. Setting dx, dy = 0\n", i);
            }

            g_dx->SetPoint(i, i, dx);
            g_dy->SetPoint(i, i, dy);
            h->Write();
        }

        g_dx->SetTitle("Shift in X;Frame;Shift (pixels)");
        g_dy->SetTitle("Shift in Y;Frame;Shift (pixels)");
        g_dx->Write("g_dx");
        g_dy->Write("g_dy");

        f->Close();

    }
    
}


void fitPeak2D() {
    // 逆FFT結果をTH2Dに読み込み済みとする
    int nx = 256; // X方向のサイズ
    int ny = 256; // Y方向のサイズ
    TH2D* h = new TH2D("h", "Cross-correlation peak", nx, 0, nx, ny, 0, ny);

    // ここで h->SetBinContent(i,j,value) で逆FFT結果を入れる
    // 例: for(int y=0;y<ny;y++) for(int x=0;x<nx;x++) h->SetBinContent(x+1,y+1,corr[y][x]);

    // ピーク周辺を切り出す（整数ピクセルでおおよそ中心を決める）
    int px = 128; // おおよそのピーク位置 X
    int py = 130; // おおよそのピーク位置 Y
    int halfwin = 5; // ±5ピクセルの範囲でフィット

    int xlow = std::max(0, px-halfwin);
    int xhigh = std::min(nx-1, px+halfwin);
    int ylow = std::max(0, py-halfwin);
    int yhigh = std::min(ny-1, py+halfwin);

    // ガウス関数定義
    TF2* f2 = new TF2("f2",
        "[0]*exp(-((x-[1])*(x-[1])/(2*[2]*[2]) + (y-[3])*(y-[3])/(2*[4]*[4]))) + [5]",
        xlow, xhigh, ylow, yhigh);

    f2->SetParameters(1.0, px, 1.0, py, 1.0, 0.0); // [A, x0, sigma_x, y0, sigma_y, B]

    // フィット
    h->Fit(f2, "RQ"); // "R"=範囲, "Q"=静かに

    double x0 = f2->GetParameter(1);
    double y0 = f2->GetParameter(3);

    printf("Peak at subpixel position: x = %.3f, y = %.3f\n", x0, y0);

    // 可視化
    TCanvas* c1 = new TCanvas();
    h->Draw("COLZ");
    f2->Draw("SURF SAME");
}
