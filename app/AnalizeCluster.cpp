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

// std::string clusterfilename = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\Cluster_analysis\\Deconv\\Cluster_TH8\\58\\top_clusters";

bool SaveClustersToROOT(const std::vector<Cluster>& input, const std::string& filename);

int main(int argc, char* argv[]) {

    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <cluster_folder>" << std::endl;
        return 1;
    }

    // フォルダ名（例: G:\\Scanning\\D2023_M3_pl002_re_rescan\\Cluster_analysis\\Deconv\\Cluster_TH8\\58\\top_clusters）
    std::string clusterfilename = argv[1];

    // .clst をロードして .root に保存
    std::vector<Cluster> clusters = LoadClusters(clusterfilename + ".clst");
    if (!SaveClustersToROOT(clusters, clusterfilename + ".root")) {
        std::cerr << "Error: Failed to save clusters to ROOT file." << std::endl;
        return 1;
    }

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
    std::vector<float> values;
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
    tree->Branch("values", &values);

    // Loop through clusters
    for (const auto& cluster : input) {
        // Clear vectors for each cluster
        xpixels.clear();
        ypixels.clear();
        zpixels.clear();
        values.clear();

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
            values.push_back(voxel.value);
        }

        // Fill the tree
        tree->Fill();
    }

    // Write the tree to the file
    tree->Write("", TObject::kOverwrite);    // 上書き保存
    file->Close();                           // ファイルを閉じる

    delete file;
    return true;
}