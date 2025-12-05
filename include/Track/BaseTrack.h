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
    void setlocalxy(float lx, float ly) { m_localx = lx; m_localy = ly; }
    float getlocalx() const { return m_localx; }
    float getlocaly() const { return m_localy; }
    void setviewid(int id) { m_viewid = id; }
    int getviewid() const { return m_viewid; }
    void setTopLayerBottomSurf(float val) { m_toplayerbottomsurf = val; }
    float getTopLayerBottomSurf() const { return m_toplayerbottomsurf; }
    void setBottomLayerTopSurf(float val) { m_bottomlayertopsurf = val; }
    float getBottomLayerTopSurf() const { return m_bottomlayertopsurf; }
    void setTopThickness(float val) { m_topthickness = val; }
    float getTopThickness() const { return m_topthickness; }
    void setBottomThickness(float val) { m_bottomthickness = val; }
    float getBottomThickness() const { return m_bottomthickness; }
    void setlocalaxpeak(float val) { m_localaxpeak = val; }
    float getlocalaxpeak() const { return m_localaxpeak; }
    void setlocalaypeak(float val) { m_localaypeak = val; }
    float getlocalaypeak() const { return m_localaypeak; }

private:
    MicroTrack m_topMicroTrack;
    MicroTrack m_bottomMicroTrack;
    float m_localx;
    float m_localy;
    int m_viewid;
    float m_toplayerbottomsurf;
    float m_bottomlayertopsurf;
    float m_topthickness;
    float m_bottomthickness;
    float m_localaxpeak = 0.0f;
    float m_localaypeak = 0.0f;
};

struct YoshimotoParams {
    float th_pos = 2.25;              //[mkm]
    float th_angle = 3.6;             //[mkm]
    float rate_pos_radial = 0.1;
    float rate_pos_lateral = 0;
    float rate_angle_radial = 0.35;
    float rate_angle_lateral = 0;
    float th_pos_radial_max = 9;      //[mkm]
    float th_pos_lateral_max = 2.25;  //[mkm]
    float th_angle_radial_max = 24.3; //[mkm]
    float th_angle_lateral_max = 3.6; //[mkm]
    float emu = 65.; // 2018 geometry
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
        float bottomborder,
        float topthick,
        float bottomthick
    ) const;
    std::vector<BaseTrack> build_universal(
        const std::vector<MicroTrack>& topTrack,
        const std::vector<MicroTrack>& bottomTrack,
        float topborder,
        float bottomborder,
        float topthickness,
        float bottomthickness
    )const;
    std::vector<BaseTrack> build_bottombase(
    const std::vector<MicroTrack>& topTrack,
    const std::vector<MicroTrack>& bottomTrack,
    float topborder,
    float bottomborder
    ) const;
};

void saveBaseTracksToNtuple(const std::vector<BaseTrack>& baseTracks, const std::string& filename, float globalxoffset, float globalyoffset);
std::vector<BaseTrack> loadBaseTracksFromNtuple(const std::string& filename);
void saveBaseTracksToNtuple(const std::vector<BaseTrack>& baseTracks, const std::string& filename);

#endif // BASETRACK_H

