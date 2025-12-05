#include "cxxopts.hpp"
#include "utility.h"
#include "SimpleConfig.h"
#include "function.h"

#include "PointCloud/PointCloud.h"

#include "Track/Track.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"



#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <unordered_map>
#include <limits> // 数値制限用
#include <filesystem> // パス操作用

#include "TH1F.h"
#include "TCanvas.h"
#include "TFile.h"
#include "TTree.h"


int main(){
    point p1{0, 0, 0, 0,0.0};
    point p2{1,10,10,10,0.0};
    point p3{3,50,50,50,0.0};
    point p4{2,40,40,40,0.0};
    std::cout << p1.x << "," << p1.y << "," << p1.z << std::endl;
    std::cout << p2.x << "," << p2.y << "," << p2.z << std::endl;
    MicroTrack mt1(p1, p2);
    MicroTrack mt2(p3, p4);
    BaseTrack bt(mt1, mt2, p3, p2);
    std::cout << "Angular check: MT1 ax = " << mt1.getTx() << ", ay = " << mt1.getTy() << std::endl;
    std::cout << "Angular check: MT2 ax = " << mt2.getTx() << ", ay = " << mt2.getTy() << std::endl;
    std::cout << "BaseTrack Angular check: bx = " << bt.getTx() << ", by = " << bt.getTy() << std::endl;
}