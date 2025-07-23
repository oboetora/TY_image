#pragma once

#include <TH1D.h>
#include <TH2D.h>
#include <TCanvas.h>
#include <TGraph.h>
#include <TAxis.h>
#include <TColor.h>
#include <TGraphErrors.h>

void CustomizeTH1D_blue(TH1D* hist, const char* xTitle, const char* yTitle, double labelSize = 0.05, double titleSize = 0.05) {
    // Set the X and Y axis titles
    hist->GetXaxis()->SetTitle(xTitle);
    hist->GetYaxis()->SetTitle(yTitle);

    // Set the title size for X and Y axis
    hist->GetXaxis()->SetTitleSize(titleSize);
    hist->GetYaxis()->SetTitleSize(titleSize);

    // Set the label size for X and Y axis
    hist->GetXaxis()->SetLabelSize(labelSize);
    hist->GetYaxis()->SetLabelSize(labelSize);

    // Set the title offset for better spacing
    hist->GetXaxis()->SetTitleOffset(1.0);
    hist->GetYaxis()->SetTitleOffset(1.4);

    // Optionally, you can also set the label font and title font
    hist->GetXaxis()->SetLabelFont(42); // Helvetica
    hist->GetYaxis()->SetLabelFont(42);
    hist->GetXaxis()->SetTitleFont(42);
    hist->GetYaxis()->SetTitleFont(42);

    // Optionally, set the title color and label color
    hist->GetXaxis()->SetTitleColor(kBlack);
    hist->GetYaxis()->SetTitleColor(kBlack);
    hist->GetXaxis()->SetLabelColor(kBlack);
    hist->GetYaxis()->SetLabelColor(kBlack);

    // Other aesthetic settings (if desired)
    hist->SetLineWidth(2); // Set line width for histogram
    hist->SetLineColor(kBlue); // Set line color for histogram

    // Set the fill color and style (if desired)

}

void CustomizeTH1F_blue(TH1F* hist, const char* xTitle, const char* yTitle, double labelSize = 0.05, double titleSize = 0.05) {
    // Set the X and Y axis titles
    hist->GetXaxis()->SetTitle(xTitle);
    hist->GetYaxis()->SetTitle(yTitle);

    // Set the title size for X and Y axis
    hist->GetXaxis()->SetTitleSize(titleSize);
    hist->GetYaxis()->SetTitleSize(titleSize);

    // Set the label size for X and Y axis
    hist->GetXaxis()->SetLabelSize(labelSize);
    hist->GetYaxis()->SetLabelSize(labelSize);

    // Set the title offset for better spacing
    hist->GetXaxis()->SetTitleOffset(1.0);
    hist->GetYaxis()->SetTitleOffset(1.4);

    // Optionally, you can also set the label font and title font
    hist->GetXaxis()->SetLabelFont(42); // Helvetica
    hist->GetYaxis()->SetLabelFont(42);
    hist->GetXaxis()->SetTitleFont(42);
    hist->GetYaxis()->SetTitleFont(42);

    // Optionally, set the title color and label color
    hist->GetXaxis()->SetTitleColor(kBlack);
    hist->GetYaxis()->SetTitleColor(kBlack);
    hist->GetXaxis()->SetLabelColor(kBlack);
    hist->GetYaxis()->SetLabelColor(kBlack);

    // Other aesthetic settings (if desired)
    hist->SetLineWidth(2); // Set line width for histogram
    hist->SetLineColor(kBlue); // Set line color for histogram

    // Set the fill color and style (if desired)

}


void CustomizeTH1D_red(TH1D* hist, const char* xTitle, const char* yTitle, double labelSize = 0.05, double titleSize = 0.05) {
    // Set the X and Y axis titles
    hist->GetXaxis()->SetTitle(xTitle);
    hist->GetYaxis()->SetTitle(yTitle);

    // Set the title size for X and Y axis
    hist->GetXaxis()->SetTitleSize(titleSize);
    hist->GetYaxis()->SetTitleSize(titleSize);

    // Set the label size for X and Y axis
    hist->GetXaxis()->SetLabelSize(labelSize);
    hist->GetYaxis()->SetLabelSize(labelSize);

    // Set the title offset for better spacing
    hist->GetXaxis()->SetTitleOffset(1.0);
    hist->GetYaxis()->SetTitleOffset(1.4);

    // Optionally, you can also set the label font and title font
    hist->GetXaxis()->SetLabelFont(42); // Helvetica
    hist->GetYaxis()->SetLabelFont(42);
    hist->GetXaxis()->SetTitleFont(42);
    hist->GetYaxis()->SetTitleFont(42);

    // Optionally, set the title color and label color
    hist->GetXaxis()->SetTitleColor(kBlack);
    hist->GetYaxis()->SetTitleColor(kBlack);
    hist->GetXaxis()->SetLabelColor(kBlack);
    hist->GetYaxis()->SetLabelColor(kBlack);

    // Other aesthetic settings (if desired)
    hist->SetLineWidth(2); // Set line width for histogram
    hist->SetLineColor(kRed); // Set line color for histogram

    // Set the fill color and style (if desired)

}

void CustomizeTH2D(TH2D* hist, const char* xTitle, const char* yTitle, const char* zTitle, double labelSize = 0.05, double titleSize = 0.05) {
    // Set the X and Y axis titles
    hist->GetXaxis()->SetTitle(xTitle);
    hist->GetYaxis()->SetTitle(yTitle);
    hist->GetZaxis()->SetTitle(zTitle);

    // Set the title size for X and Y axis
    hist->GetXaxis()->SetTitleSize(titleSize);
    hist->GetYaxis()->SetTitleSize(titleSize);
    hist->GetZaxis()->SetTitleSize(titleSize);

    // Set the label size for X and Y axis
    hist->GetXaxis()->SetLabelSize(labelSize);
    hist->GetYaxis()->SetLabelSize(labelSize);
    hist->GetZaxis()->SetLabelSize(labelSize);

    // Set the title offset for better spacing
    hist->GetXaxis()->SetTitleOffset(1.0);
    hist->GetYaxis()->SetTitleOffset(1.4);
    hist->GetZaxis()->SetTitleOffset(1.4);

    // Optionally, you can also set the label font and title font
    hist->GetXaxis()->SetLabelFont(42); // Helvetica
    hist->GetYaxis()->SetLabelFont(42);
    hist->GetZaxis()->SetLabelFont(42);
    hist->GetXaxis()->SetTitleFont(42);
    hist->GetYaxis()->SetTitleFont(42);
    hist->GetZaxis()->SetTitleFont(42);

    // Optionally, set the title color and label color
    hist->GetXaxis()->SetTitleColor(kBlack);
    hist->GetYaxis()->SetTitleColor(kBlack);
    hist->GetZaxis()->SetTitleColor(kBlack);
    hist->GetXaxis()->SetLabelColor(kBlack);
    hist->GetYaxis()->SetLabelColor(kBlack);
    hist->GetZaxis()->SetLabelColor(kBlack);

    // Other aesthetic settings (if desired)
    // hist->SetLineWidth(1); // Set line width for histogram
    // hist->SetLineColor(kRed); // Set line color for histogram
    hist->SetMarkerStyle(3);
    hist->SetMarkerSize(0.1);
    // Set the fill color and style (if desired)

}


void CustomizeTGraph(TGraph* graph, const char* xTitle, const char* yTitle, double labelSize = 0.05, double titleSize = 0.05) {
    if (!graph) {
        std::cerr << "Error: TGraph pointer is null!" << std::endl;
        return;
    }
    // Set the X and Y axis titles
    graph->GetXaxis()->SetTitle(xTitle);
    graph->GetYaxis()->SetTitle(yTitle);

    // Set the title size for X and Y axis
    graph->GetXaxis()->SetTitleSize(titleSize);
    graph->GetYaxis()->SetTitleSize(titleSize);

    // Set the label size for X and Y axis
    graph->GetXaxis()->SetLabelSize(labelSize);
    graph->GetYaxis()->SetLabelSize(labelSize);

    // Set the title offset for better spacing
    graph->GetXaxis()->SetTitleOffset(1.0);
    graph->GetYaxis()->SetTitleOffset(1.4);

    // Optionally, set the label font and title font
    graph->GetXaxis()->SetLabelFont(42); // Helvetica
    graph->GetYaxis()->SetLabelFont(42);
    graph->GetXaxis()->SetTitleFont(42);
    graph->GetYaxis()->SetTitleFont(42);

    // Optionally, set the title color and label color
    graph->GetXaxis()->SetTitleColor(kBlack);
    graph->GetYaxis()->SetTitleColor(kBlack);
    graph->GetXaxis()->SetLabelColor(kBlack);
    graph->GetYaxis()->SetLabelColor(kBlack);

    // Set the line color for the graph (without changing the line width or fill color)
    graph->SetLineColor(kBlue);

    // Set the marker style and size
    graph->SetMarkerStyle(20);
    graph->SetMarkerSize(0.8);

    // Remove fill color
    graph->SetFillStyle(0);  // No fill
    graph->SetFillColor(0);  // No fill
}


void CustomizeTGraphErrors(TGraphErrors* graph, const char* xTitle, const char* yTitle, double labelSize = 0.05, double titleSize = 0.05) {
    if (!graph) {
        std::cerr << "Error: TGraph pointer is null!" << std::endl;
        return;
    }
    // Set the X and Y axis titles
    graph->GetXaxis()->SetTitle(xTitle);
    graph->GetYaxis()->SetTitle(yTitle);

    // Set the title size for X and Y axis
    graph->GetXaxis()->SetTitleSize(titleSize);
    graph->GetYaxis()->SetTitleSize(titleSize);

    // Set the label size for X and Y axis
    graph->GetXaxis()->SetLabelSize(labelSize);
    graph->GetYaxis()->SetLabelSize(labelSize);

    // Set the title offset for better spacing
    graph->GetXaxis()->SetTitleOffset(1.0);
    graph->GetYaxis()->SetTitleOffset(1.4);

    // Optionally, set the label font and title font
    graph->GetXaxis()->SetLabelFont(42); // Helvetica
    graph->GetYaxis()->SetLabelFont(42);
    graph->GetXaxis()->SetTitleFont(42);
    graph->GetYaxis()->SetTitleFont(42);

    // Optionally, set the title color and label color
    graph->GetXaxis()->SetTitleColor(kBlack);
    graph->GetYaxis()->SetTitleColor(kBlack);
    graph->GetXaxis()->SetLabelColor(kBlack);
    graph->GetYaxis()->SetLabelColor(kBlack);

    // Set the line color for the graph (without changing the line width or fill color)
    graph->SetLineColor(kBlue);

    // Set the marker style and size
    graph->SetMarkerStyle(20);
    graph->SetMarkerSize(0.8);

    // Remove fill color
    graph->SetFillStyle(0);  // No fill
    graph->SetFillColor(0);  // No fill
}

void NormalizeTH1D(TH1D* hist){
    int bins = hist->GetNbinsX();
    double maximum=0;
    for(int i=0;i<bins;i++){
        double tmp = hist->GetBinContent(i+1);
        if(maximum<tmp) maximum = tmp;
    }
    hist->Scale(1.0/maximum);
}
