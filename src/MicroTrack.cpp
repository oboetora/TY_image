#include "Track/MicroTrack.h"
#include <TFile.h>
#include <TTree.h>
#include <iostream>
#include <vector>

void saveMicroTracks(const std::vector<MicroTrack>& tracks, const std::string& filename) {
    TFile* file = TFile::Open(filename.c_str(), "RECREATE");
    if (file->IsZombie()) {
        std::cerr << "Error: Could not open ROOT file for writing: " << filename << std::endl;
        return;
    }

    TTree* tree = new TTree("nt", "MicroTrack data");

    long long rawid = 0, rawid1 = 0, rawid2 = 0;
    float x = 0, y = 0, ax = 0, ay = 0;
    int pl = 0, isg = 0, ph1 = 0, pos1 = 0, col1 = 0, row1 = 0, zone1 = 0, isg1 = 0;
    int ph2 = 0, pos2 = 0, col2 = 0, row2 = 0, zone2 = 0, isg2 = 0;
    float ax1 = 0, ay1 = 0, x1 = 0, y1 = 0, z1 = 0, ax2 = 0, ay2 = 0, x2 = 0, y2 = 0, z2 = 0;
    int layerID = 0;
    std::vector<float> points_x, points_y, points_z;

    tree->Branch("rawid", &rawid, "rawid/L");
    tree->Branch("pl", &pl, "pl/I");
    tree->Branch("isg", &isg, "isg/I");
    tree->Branch("ax", &ax, "ax/F");
    tree->Branch("ay", &ay, "ay/F");
    tree->Branch("x", &x, "x/F");
    tree->Branch("y", &y, "y/F");
    tree->Branch("ph1", &ph1, "ph1/I");
    tree->Branch("pos1", &pos1, "pos1/I");
    tree->Branch("col1", &col1, "col1/I");
    tree->Branch("row1", &row1, "row1/I");
    tree->Branch("zone1", &zone1, "zone1/I");
    tree->Branch("isg1", &isg1, "isg1/I");
    tree->Branch("ph2", &ph2, "ph2/I");
    tree->Branch("pos2", &pos2, "pos2/I");
    tree->Branch("col2", &col2, "col2/I");
    tree->Branch("row2", &row2, "row2/I");
    tree->Branch("zone2", &zone2, "zone2/I");
    tree->Branch("isg2", &isg2, "isg2/I");
    tree->Branch("ax1", &ax1, "ax1/F");
    tree->Branch("ay1", &ay1, "ay1/F");
    tree->Branch("x1", &x1, "x1/F");
    tree->Branch("y1", &y1, "y1/F");
    tree->Branch("z1", &z1, "z1/F");
    tree->Branch("ax2", &ax2, "ax2/F");
    tree->Branch("ay2", &ay2, "ay2/F");
    tree->Branch("x2", &x2, "x2/F");
    tree->Branch("y2", &y2, "y2/F");
    tree->Branch("z2", &z2, "z2/F");
    tree->Branch("rawid1", &rawid1, "rawid1/L");
    tree->Branch("rawid2", &rawid2, "rawid2/L");
    tree->Branch("layerID", &layerID, "layerID/I");
    tree->Branch("points_x", &points_x);
    tree->Branch("points_y", &points_y);
    tree->Branch("points_z", &points_z);

    for (const auto& track : tracks) {
        // デバッグ出力: track.pointsのサイズ
        std::cout << "[DEBUG] track.points.size() = " << track.points.size() << std::endl;

        // x1, x2, y1, y2, ax1, ax2, ay1, ay2 には何も書き込まない（初期値のまま）

        // ph1, ph2 には点列数をセット
        ph1 = static_cast<int>(track.points.size());
        ph2 = static_cast<int>(track.points.size());

        // その他の情報
        auto p1 = track.getPoint1();
        auto p2 = track.getPoint2();
        z1 = p1.z;
        z2 = p2.z;
        x = (p1.x + p2.x) / 2.0f;
        y = (p1.y + p2.y) / 2.0f;
        ax = track.getTx();
        ay = track.getTy();
        layerID = track.getLayerID();

        points_x.clear();
        points_y.clear();
        points_z.clear();

        // デバッグ出力: クリア直後のpoints_x.size()
        std::cout << "[DEBUG] points_x.size() after clear = " << points_x.size() << std::endl;

        for (const auto& pt : track.points) {
            points_x.push_back(pt.x);
            points_y.push_back(pt.y);
            points_z.push_back(pt.z);
        }

        // デバッグ出力: push_back後のpoints_x.size()
        std::cout << "[DEBUG] points_x.size() after push = " << points_x.size() << std::endl;

        tree->Fill();
    }

    tree->Write();
    file->Close();
    std::cout << "MicroTracks saved to Ntuple in ROOT file: " << filename << std::endl;
}

// MicroTrackのロード関数
std::vector<MicroTrack> loadMicroTracks(const std::string& filename) {
    std::vector<MicroTrack> tracks;
    TFile* file = TFile::Open(filename.c_str(), "READ");
    if (!file || file->IsZombie()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return tracks;
    }
    TTree* tree = nullptr;
    file->GetObject("nt", tree);
    if (!tree) {
        std::cerr << "Error: TTree 'nt' not found in file " << filename << std::endl;
        file->Close();
        return tracks;
    }

    float x = 0, y = 0, ax = 0, ay = 0, z1 = 0, z2 = 0;
    int layerID = 0;
    int ph1 = 0;
    std::vector<float> points_x, points_y, points_z;
    std::vector<float>* ptrx = &points_x;
    std::vector<float>* ptry = &points_y;
    std::vector<float>* ptrz = &points_z;

    tree->SetBranchAddress("x", &x);
    tree->SetBranchAddress("y", &y);
    tree->SetBranchAddress("ax", &ax);
    tree->SetBranchAddress("ay", &ay);
    tree->SetBranchAddress("z1", &z1);
    tree->SetBranchAddress("z2", &z2);
    tree->SetBranchAddress("layerID", &layerID);
    tree->SetBranchAddress("ph1", &ph1);
    tree->SetBranchAddress("points_x", &ptrx);
    tree->SetBranchAddress("points_y", &ptry);
    tree->SetBranchAddress("points_z", &ptrz);

    Long64_t nentries = tree->GetEntries();
    for (Long64_t i = 0; i < nentries; ++i) {
        tree->GetEntry(i);
        MicroTrack track({0,x,y,0,0}, ax, ay);
        // 点列の復元
        points_x.resize(ph1);
        points_y.resize(ph1);
        points_z.resize(ph1);
        track.points.clear();

        for (size_t j = 0; j < ph1; ++j) {
            track.points.push_back({0, points_x[j], points_y[j], points_z[j], 0.0f});
        }
        tracks.push_back(track);
    }

    file->Close();
    return tracks;
}

std::vector<MicroTrack> MicroTrackBuilder::build(const PointCloud& cloud) const {
    std::vector<std::vector<point>> lines = LineDetection(
        cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc
    );
    std::vector<MicroTrack> microTracks;
    for (const auto& line : lines) {
        if (line.size() < 2) continue;
        Track track = linearFit(line);
        MicroTrack microTrack(track.getPoint1(), track.getPoint2());
        microTrack.setLayerID(LayerID);
        microTrack.points = line;
        microTracks.push_back(microTrack);
    }
    return microTracks;
}