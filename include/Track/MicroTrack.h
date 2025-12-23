#ifndef MicroTrack_H
#define MicroTrack_H

#include "utility.h"
#include "AlgorithmList.h"

#include "Cluster/Cluster.h"
#include "PointCloud/PointCloud.h"
#include "LineDetection/LineDetection.h"
#include "Track/Track.h"
#include "Track/Tracking.h"


#include <vector>
#include <cmath>
#include <algorithm>
#include <string>
#include <math.h>

#ifndef M_PI 
#define M_PI 3.14159265358979323846
#endif

#define TopLayer 0
#define BottomLayer 1

class MicroTrack : public Track {
public:
    MicroTrack() = default;
    MicroTrack(point p1, point p2) : Track(p1, p2) {}
    MicroTrack(point p1, float ax, float ay) : Track(p1, ax, ay) {}
    ~MicroTrack() = default;
    void setLayerID(int layer) { LayerID = layer; }
    int getLayerID() const { return LayerID; }
    std::vector<point> getPoints() const { return points; }
    void setlocalxy(float lx, float ly) { m_localx = lx; m_localy = ly; }
    float getlocalx() const { return m_localx; }
    float getlocaly() const { return m_localy; }
    // 必要なら点列を保持
    std::vector<point> points;

    //代入オペレータを定義
    MicroTrack& operator=(const MicroTrack&) = default;
private:
    int LayerID = TopLayer;
    float m_localx;
    float m_localy;
};

// MicroTrack保存用の非メンバ関数
void saveMicroTracks(const std::vector<MicroTrack>& tracks, const std::string& filename, float globalxoffset, float globalyoffset);

// 追加: MicroTrackのロード関数
std::vector<MicroTrack> loadMicroTracks(const std::string& filename);

std::vector<MicroTrack> GhostRejection(std::vector<MicroTrack>& input_tracks, float distance_threshold, float angle_threshold);

class MicroTrackBuilder {
private:
    float cylinderRadius;
    float cylinderHeight;
    int minInliers;
    float voxelSize;
    int LayerID;
    LineCandidateCut cutFunc;

public:
    MicroTrackBuilder(
        float radius = 1.0f,
        float height = 1.0f,
        int minInliers = 5,
        float voxelSize = 100.0f,
        int layerID = TopLayer,
        LineCandidateCut cut = nullptr
    )
        : cylinderRadius(radius),
          cylinderHeight(height),
          minInliers(minInliers),
          voxelSize(voxelSize),
          LayerID(layerID),
          cutFunc(cut)
    {}

    void setLayerID(int layer) { LayerID = layer; }
    int getLayerID() const { return LayerID; }
    void setCutFunc(LineCandidateCut cut) { cutFunc = cut; }

    std::vector<MicroTrack> build(const PointCloud& cloud, std::string LineDetectionAlgorithm, std::string FitAlgorithm) const;
    std::vector<MicroTrack> build_LinearFit(const PointCloud& cloud) const;
    std::vector<MicroTrack> build_FixedFit(const PointCloud& cloud, float borderz) const;
    std::vector<MicroTrack> build_candidateLinedetection(const PointCloud& cloud, const PointCloud& candidate_cloud) const ;
};

bool Refit(std::vector<MicroTrack>& tracks, float borderz = 0.0f);
bool JustRefit(std::vector<MicroTrack>& tracks);
bool Refit_weighted(std::vector<MicroTrack>& tracks, float factor, float standardz);
bool Refit_LocalZPeak(std::vector<MicroTrack>& tracks);

float calcDistance(const MicroTrack& tr1, const MicroTrack& tr2, float centerofbase);
float calcAngle(const MicroTrack& tr1, const MicroTrack& tr2);
bool merge(std::string algorithm, std::vector<MicroTrack>& input_tracks, double centerofbase, double d_thresh, double th_thresh);
MicroTrack mergeTracks(const MicroTrack& tr1, const MicroTrack& tr2);
bool mergeTracksRecursive(std::vector<MicroTrack>& input_tracks, double centerofbase, double d_thresh, double th_thresh, int recursionLevel = 0);
bool mergeTracks2DDistance(std::vector<MicroTrack>& input_tracks, double d_thresh);
bool mergeTracks2DDistanceIterative(std::vector<MicroTrack>& input_tracks, double d_thresh);
bool mergeTracksConnection(std::vector<MicroTrack> &input_tracks, double d_thresh);
#endif // MicroTrack_H


#ifdef __ROOTCLING__
#pragma link C++ class std::vector<float>+;
#endif
