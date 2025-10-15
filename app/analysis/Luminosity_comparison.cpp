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

std::string ImgaeDir1 = "G:\\Test\\LumiTest\\8bit\\frame_250.raw";
std::string ImgaeDir2 = "G:\\Test\\LumiTest\\10bit\\frame_250.raw";

int width = 1280;
int height = 1024;

int firstbitdepth = 8;
int secondbitdepth = 10;

int depth = 1;


int main(int argc, char* argv[]){

    std::cout << "Loading images..." << std::endl;
    ImageND img1(width, height, depth);
    ImageND img2(width,height, depth);

    loadImageAuto(ImgaeDir1, img1, firstbitdepth, true);
    loadImageAuto(ImgaeDir2, img2, secondbitdepth, true);

    TH2D* h = new TH2D("h", "Luminosity comparison", 256, 0, 255, 1023, 0, 1023);
    TH1D* hx = new TH1D("hx", "Luminosity comparison X", 255, 0, 255);
    TH1D* hy = new TH1D("hy", "Luminosity comparison Y", 1023, 0, 1023);

    TH1D* hdiv = new TH1D("hdiv", "Luminosity ratio", 1000, 2, 6);

    int datasize = width * height * depth;

    std::cout << "Filling histogram..." << std::endl;
    for(int i = 0;i < datasize; i++){
        int lum1 = static_cast<float>(img1.data[i]* (pow(2, firstbitdepth) - 1));
        int lum2 = static_cast<float>(img2.data[i]* (pow(2, secondbitdepth) - 1));
        h->Fill(lum1, lum2);
        hx->Fill(lum1);
        hy->Fill(lum2);
        float ratio = static_cast<float>(lum2) / static_cast<float>(lum1);
        hdiv->Fill(ratio);
        if(i % 100000 == 0){
            std::cout << "Processed " << i << " / " << datasize << " pixels." << std::endl;
        }
    }
    float rate = static_cast<float>(pow(2, secondbitdepth) - 1) / static_cast<float>(pow(2, firstbitdepth) - 1);

    TF1 *line = new TF1("line", Form("%f*x", rate), 0, 255);


    TCanvas* c1 = new TCanvas("c1", "Luminosity comparison", 800, 600);
    std::cout << "Drawing histogram..." << std::endl;
    h->Draw("COLZ");
    c1->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison.png");
    c1->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison.root");
    h->Fit("line", "R");
    c1->Update();
    c1->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison_fit.png");
    c1->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison_fit.root"); 

    TCanvas *cx = new TCanvas("cx", "Luminosity comparison X", 800, 600);
    hx->Draw();
    cx->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison_X.png");
    cx->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison_X.root");
    TCanvas *cy = new TCanvas("cy", "Luminosity comparison Y", 800, 600);
    hy->Draw();
    cy->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison_Y.png");
    cy->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_comparison_Y.root");
    std::cout << "Done." << std::endl;

    TCanvas *cdiv = new TCanvas("cdiv", "Luminosity ratio", 800, 600);
    hdiv->Draw();
    cdiv->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_ratio.png");
    cdiv->SaveAs("G:\\Test\\LumiTest\\plot\\Luminosity_ratio.root");

    return 0;

}