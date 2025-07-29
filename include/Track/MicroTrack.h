#ifndef MicroTrack_H
#define MicroTrack_H

#include "utility.h"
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

    // 必要なら点列を保持
    std::vector<point> points;

private:
    int LayerID = TopLayer;
};

// MicroTrack保存用の非メンバ関数
void saveMicroTracks(const std::vector<MicroTrack>& tracks, const std::string& filename);

// 追加: MicroTrackのロード関数
std::vector<MicroTrack> loadMicroTracks(const std::string& filename);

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

    std::vector<MicroTrack> build(const PointCloud& cloud) const;
    
};

inline double calcDistance(const MicroTrack& tr1, const MicroTrack& tr2, double centerofbase) {
    // 各直線の端点を取得
    point p1_1 = tr1.getPoint1();
    point p1_2 = tr1.getPoint2();
    point p2_1 = tr2.getPoint1();
    point p2_2 = tr2.getPoint2();

    // Z 軸方向の中心からの距離を計算
    double z1 = (p1_1.z + p1_2.z) / 2.0 - centerofbase;
    double z2 = (p2_1.z + p2_2.z) / 2.0 - centerofbase;

    // X, Y 軸方向の距離を計算
    double dx = (p1_1.x + p1_2.x) / 2.0 - (p2_1.x + p2_2.x) / 2.0;
    double dy = (p1_1.y + p1_2.y) / 2.0 - (p2_1.y + p2_2.y) / 2.0;

    // 3次元距離を計算
    return sqrt(dx * dx + dy * dy + z1 * z1);
}

// 2つの直線 (MicroTrack) 間の角度を計算する関数
inline double calcAngle(const MicroTrack& tr1, const MicroTrack& tr2) {
    // 各直線の端点を取得
    point p1_1 = tr1.getPoint1();
    point p1_2 = tr1.getPoint2();
    point p2_1 = tr2.getPoint1();
    point p2_2 = tr2.getPoint2();

    // 方向ベクトルを計算
    double dx1 = p1_2.x - p1_1.x;
    double dy1 = p1_2.y - p1_1.y;
    double dz1 = p1_2.z - p1_1.z;
    double dx2 = p2_2.x - p2_1.x;
    double dy2 = p2_2.y - p2_1.y;
    double dz2 = p2_2.z - p2_1.z;

    // 内積を計算
    double dotProduct = dx1 * dx2 + dy1 * dy2 + dz1 * dz2;

    // 各ベクトルの長さを計算
    double magnitude1 = sqrt(dx1 * dx1 + dy1 * dy1 + dz1 * dz1);
    double magnitude2 = sqrt(dx2 * dx2 + dy2 * dy2 + dz2 * dz2);

    // 角度を計算 (ラジアン)
    double cosTheta = dotProduct / (magnitude1 * magnitude2);
    double theta = acos(cosTheta);

    // 角度を度数に変換
    return theta * 180.0 / M_PI;
}

inline MicroTrack mergeTracks(const MicroTrack& tr1, const MicroTrack& tr2) {
    MicroTrack newTrack;

    // 点群を結合
    std::vector<point> combinedPoints = tr1.getPoints();
    combinedPoints.insert(combinedPoints.end(), tr2.getPoints().begin(), tr2.getPoints().end());

    // 新しい直線にフィット
    Track fittedTrack = linearFit(combinedPoints);

    // MicroTrack にフィット結果を設定
    newTrack.createTrackFromPoints(fittedTrack.getPoint1(), fittedTrack.getPoint2());
    newTrack.points = combinedPoints;

    return newTrack;
}

inline void mergeTracksRecursive(std::vector<MicroTrack>& input_tracks, double centerofbase, double d_thresh, double th_thresh) {
    // std::cout << "Starting track merging (recursive)" << std::endl;

    bool merged = false; // マージが行われたかどうか

    // 可能なすべての組み合わせを試す
    for (size_t i = 0; i < input_tracks.size(); ++i) {
        for (size_t j = i + 1; j < input_tracks.size(); ++j) {
            MicroTrack& tr1 = input_tracks[i];
            MicroTrack& tr2 = input_tracks[j];

            double D = calcDistance(tr1, tr2, centerofbase);
            double Theta = calcAngle(tr1, tr2);

            if ((D < d_thresh && std::abs(Theta) < th_thresh) || (D < d_thresh && std::abs(Theta - 180) < th_thresh)) {
                // std::cout << "Merging tracks " << i << " and " << j << std::endl;
                MicroTrack merged_track = mergeTracks(tr1, tr2);

                // マージされたトラックを削除
                input_tracks.erase(input_tracks.begin() + std::max(i,j)); // jが大きい方から消さないとiteratorが無効になる
                input_tracks.erase(input_tracks.begin() + std::min(i,j));

                // 新しいトラックを追加
                input_tracks.push_back(merged_track);

                merged = true;
                break; // マージしたら、外側のループを再開
            }
        }
        if (merged) break; // マージしたら、外側のループを再開
    }

    // マージが行われた場合は、再帰的に呼び出す
    if (merged) {
        mergeTracksRecursive(input_tracks, centerofbase, d_thresh, th_thresh);
    }
    else {
        std::cout << "Track merging complete. " << input_tracks.size() << " tracks remaining." << std::endl;
    }
}

#endif // MicroTrack_H

#ifdef __ROOTCLING__
#pragma link C++ class std::vector<float>+;
#endif