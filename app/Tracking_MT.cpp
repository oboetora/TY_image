#include "Image/ImageND.h"
#include "Track/Track.h"
#include "Image/RawIO.h"
#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"

#include <iostream>
#include <vector>
#include <fstream>
#include <string>


std::string inputDir = "G:\\Scanning\\D2023_M3_pl002_re_rescan\\" + std::to_string(0) + "\\";
std::string MT_outputDir = inputDir + "\\MicroTracks_ZSC\\";
std::string BT_outputDir = inputDir + "\\BaseTracks_ZSC\\";
std::string inputFilename = inputDir + "\\Basic_Preparation_ZSC\\BGDIFF\\";

int main(void){
    ImageND input(640, 512, 200);
    loadImageAuto(inputFilename, input, 8, true);

    std::vector< Cluster> clusters = Clustering(input, 10/255.0, CLST_DFS);
    std::cout << "Clusters found: " << clusters.size() << std::endl;
    

}