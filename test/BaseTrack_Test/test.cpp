#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"
#include "PointCloud/PointCloud.h"
#include <random>
#include <cstdio>
#include <iostream>
#include <TROOT.h>
#include <vector>

struct RootDictLoader {
    RootDictLoader() {
        gROOT->ProcessLine("#include <vector>");
    }
};
RootDictLoader _rootDictLoader;
TEST_CASE("BaseTrack Save and Load Test") {
    // 1. Create some sample MicroTracks
    point p1 = { 1.0f, 2.0f, 3.0f };
    point p2 = { 4.0f, 5.0f, 6.0f };
    MicroTrack mt1(p1, p2);
    mt1.setLayerID(TopLayer);
    mt1.points.push_back(p1);
    mt1.points.push_back(p2);

    point p3 = { 7.0f, 8.0f, 9.0f };
    point p4 = { 10.0f, 11.0f, 12.0f };
    MicroTrack mt2(p3, p4);
    mt2.setLayerID(BottomLayer);
    mt2.points.push_back(p3);
    mt2.points.push_back(p4);

    

    // 2. Create a BaseTrack from the MicroTracks
    BaseTrack bt(mt1, mt2, p2, p3);

    // 3. Store the BaseTrack in a vector
    std::vector<BaseTrack> baseTracks;
    baseTracks.push_back(bt);

    // 4. Define the output file name
    std::string filename = "basetrack_test.root";

    // 5. Save the BaseTracks to a ROOT file
    saveBaseTracksToNtuple(baseTracks, filename);

    // 6. Load the BaseTracks from the ROOT file
    std::vector<BaseTrack> loadedBaseTracks = loadBaseTracksFromNtuple(filename);

    // 7. Perform assertions to check if the data was saved and loaded correctly
    REQUIRE(loadedBaseTracks.size() == 1);

    BaseTrack& loaded_bt = loadedBaseTracks[0];
    REQUIRE(loaded_bt.getTopMicroTrack().getLayerID() == TopLayer);
    REQUIRE(loaded_bt.getBottomMicroTrack().getLayerID() == BottomLayer);

    REQUIRE(loaded_bt.getTopMicroTrack().getTx() == mt1.getTx());
    REQUIRE(loaded_bt.getTopMicroTrack().getTy() == mt1.getTy());
    REQUIRE(loaded_bt.getTopMicroTrack().getPoint1().z == mt1.getPoint1().z);

    REQUIRE(loaded_bt.getBottomMicroTrack().getPoint1().x == mt2.getPoint1().x);
    REQUIRE(loaded_bt.getBottomMicroTrack().getPoint1().y == mt2.getPoint1().y);
    REQUIRE(loaded_bt.getBottomMicroTrack().getPoint1().z == mt2.getPoint1().z);

    REQUIRE(loaded_bt.getTopMicroTrack().getPoints().size() == mt1.getPoints().size());
    REQUIRE(loaded_bt.getBottomMicroTrack().getPoints().size() == mt2.getPoints().size());

    // Check the points
    REQUIRE(loaded_bt.getTopMicroTrack().getPoints()[0].x == mt1.getPoints()[0].x);
    REQUIRE(loaded_bt.getTopMicroTrack().getPoints()[0].y == mt1.getPoints()[0].y);
    REQUIRE(loaded_bt.getTopMicroTrack().getPoints()[0].z == mt1.getPoints()[0].z);

    REQUIRE(loaded_bt.getBottomMicroTrack().getPoints()[0].x == mt2.getPoints()[0].x);
    REQUIRE(loaded_bt.getBottomMicroTrack().getPoints()[0].y == mt2.getPoints()[0].y);
    REQUIRE(loaded_bt.getBottomMicroTrack().getPoints()[0].z == mt2.getPoints()[0].z);

}