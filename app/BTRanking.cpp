#include "Track/BaseTrack.h"
#include "Track/MicroTrack.h"
#include "utility.h"
#include <vector>

#include <cmath>
#include <iostream>
#include <TFile.h>
#include <TTree.h>

int main(void){
    std::string filename = "base_tracks.root";
    std::vector< BaseTrack> baseTracks = loadBaseTracksFromNtuple(filename);
    if (baseTracks.empty()) {
        std::cerr << "No BaseTracks loaded from the file." << std::endl;
        return 1;
    }
    for(int i=0;i<baseTracks.size();++i){
        
    }
}