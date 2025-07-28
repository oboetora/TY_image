#ifndef BASETRACK_H
#define BASETRACK_H

#include "Track/Track.h"
#include "Track/MicroTrack.h"

#include "utility.h"
#include <vector>

#include <TFile.h>
#include <TTree.h>
#include <iostream>
#include <string>

// BaseTrack: 上下2層のMicroTrackを持ち、Trackを継承
class BaseTrack : public Track {
public:
    BaseTrack() = default;
    BaseTrack(const MicroTrack& top, const MicroTrack& bottom, const point& p1, const point& p2);
    ~BaseTrack() = default;

    void setTopMicroTrack(const MicroTrack& mt) { m_topMicroTrack = mt; }
    void setBottomMicroTrack(const MicroTrack& mt) { m_bottomMicroTrack = mt; }
    const MicroTrack& getTopMicroTrack() const { return m_topMicroTrack; }
    const MicroTrack& getBottomMicroTrack() const { return m_bottomMicroTrack; }

private:
    MicroTrack m_topMicroTrack;
    MicroTrack m_bottomMicroTrack;
};

struct YoshimotoParams {
    double th_pos = 2.25;              //[mkm]
    double th_angle = 3.6;             //[mkm]
    double rate_pos_radial = 0.1;
    double rate_pos_lateral = 0;
    double rate_angle_radial = 0.35;
    double rate_angle_lateral = 0;
    double th_pos_radial_max = 9;      //[mkm]
    double th_pos_lateral_max = 2.25;  //[mkm]
    double th_angle_radial_max = 24.3; //[mkm]
    double th_angle_lateral_max = 3.6; //[mkm]
    double emu = 65.; // 2018 geometry
};

class BaseTrackBuilder {
private:
    int m_minimumPulseHeight;
    YoshimotoParams m_params;

public:
    BaseTrackBuilder(int minPH, const YoshimotoParams& params, float baseoffset)
        : m_minimumPulseHeight(minPH), m_params(params) {}

    std::vector<BaseTrack> build(
        const std::vector<MicroTrack>& topTrack,
        const std::vector<MicroTrack>& bottomTrack,
        float topborder,
        float bottomborder
    ) const;
};

void saveBaseTracksToNtuple(const std::vector<BaseTrack>& baseTracks, const std::string& filename);
std::vector<BaseTrack> loadBaseTracksFromNtuple(const std::string& filename);


#endif // BASETRACK_H

