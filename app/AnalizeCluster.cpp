#include "Cluster/Cluster.h"
#include <string>
#include <vector>
#include <numeric>
#include <cmath>
#include <map>

#include <fstream>
#include <iostream>
#include "TTree.h"
#include "TFile.h"

std::string clusterfilename = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\58\\Basic_Preparation_ZSC\\BGDIFF\\epsilon_1.0e-23_noiseImage_threshold_0.1\\top\\cluster\\top_clusters";

bool SaveClustersToROOT(const std::vector<Cluster>& input, const std::string& filename);

int main(void){

    std::vector< Cluster> clusters = LoadClusters(clusterfilename + ".clst");
    SaveClustersToROOT(clusters, clusterfilename+".root");
    
    return 0;
}

bool SaveClustersToROOT(const std::vector<Cluster>& input, const std::string& filename) {
    TFile* file = new TFile(filename.c_str(), "RECREATE");
    if (!file->IsOpen()) {
        std::cerr << "Error: Could not open ROOT file for saving clusters." << std::endl;
        return false;
    }

    TTree* tree = new TTree("Clusters", "Cluster data");

    // Branch variables
    int width, height, depth, size;
    std::vector<int> xpixels, ypixels, zpixels;
    float x,y,z;

    // Set branch addresses
    tree->Branch("width", &width, "width/I");
    tree->Branch("height", &height, "height/I");
    tree->Branch("depth", &depth, "depth/I");
    tree->Branch("size", &size, "size/I");
    tree->Branch("x",&x,"x/F");
    tree->Branch("y",&y,"y/F");
    tree->Branch("z",&z,"z/F");
    tree->Branch("xpixels", &xpixels);
    tree->Branch("ypixels", &ypixels);
    tree->Branch("zpixels", &zpixels);

    // Loop through clusters
    for (const auto& cluster : input) {
        // Clear vectors for each cluster
        xpixels.clear();
        ypixels.clear();
        zpixels.clear();

        // Get cluster dimensions
        width = cluster.getWidth();
        height = cluster.getHeight();
        depth = cluster.getDepth();
        size = cluster.getSize();
        x = cluster.getCOG().x;
        y = cluster.getCOG().y;
        z = cluster.getCOG().z;

        // Fill pixel data
        const std::vector<voxel>& data = cluster.getData();
        for (const auto& voxel : data) {
            xpixels.push_back(voxel.x);
            ypixels.push_back(voxel.y);
            zpixels.push_back(voxel.z);
        }

        // Fill the tree
        tree->Fill();
    }

    // Write the tree to the file
    tree->Write();
    file->Close();
    delete file;
    return true;
}