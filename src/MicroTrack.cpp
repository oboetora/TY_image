#include "Track/MicroTrack.h"
#include <TFile.h>
#include <TTree.h>
#include <TClonesArray.h>
#include <TVector3.h>
#include <iostream>
#include <vector>

#include <iostream>
#include <cmath>
#include <limits> // NaN, Inf チェック用

#include "AlgorithmList.h"



std::vector<MicroTrack> MicroTrackBuilder::build(const PointCloud& cloud, std::string LineDetectionAlgorithm, std::string FitAlgorithm) const {
    std::vector<std::vector<point>> lines = LineDetection(
        LineDetectionAlgorithm, cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc
    );
    std::vector<MicroTrack> microTracks;


    for (const auto& line : lines) {
        if (line.size() < 2) continue;
        Track track = Fit(FitAlgorithm, line);

        MicroTrack microTrack(track.getPoint1(), track.getPoint2());
        microTrack.setLayerID(LayerID);
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2)
        && (microTrack.getPoint1().x != 0 && microTrack.getPoint1().y != 0)
        && (microTrack.getPoint2().x != 0 && microTrack.getPoint2().y != 0 && microTrack.getPoint2().z != 0);
        if(!passed){
            std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        microTracks.push_back(microTrack);
    }
    return microTracks;
}

std::vector< MicroTrack> MicroTrackBuilder::build_LinearFit(const PointCloud& cloud) const {

    std::vector<std::vector<point>> lines = LineDetection_ranking(
        cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc
    );
    std::vector<MicroTrack> microTracks;


    for (const auto& line : lines) {
        if (line.size() < 2) continue;
            #ifdef LinearFit 
            Track track = linearFit(line);
            #elif WeightedLinearFit
            Track track = weightedLinearFit(line);
            #else
            std::cout << "Warning: No linear fit method defined. Using default linear fit." << std::endl;
            Track track = linearFit(line);
            #endif

        
        MicroTrack microTrack(track.getPoint1(), track.getPoint2());
        microTrack.setLayerID(LayerID);
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2)
        && (microTrack.getPoint1().x != 0 && microTrack.getPoint1().y != 0)
        && (microTrack.getPoint2().x != 0 && microTrack.getPoint2().y != 0 && microTrack.getPoint2().z != 0);
        if(!passed){
            std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        microTracks.push_back(microTrack);
    }


    return microTracks;
}


std::vector<MicroTrack> MicroTrackBuilder::build_FixedFit(const PointCloud& cloud, float borderz) const {
    std::vector<std::vector<point>> lines = LineDetection(
        cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc
    );
    std::vector<MicroTrack> microTracks;

    for (const auto& line : lines) {
        if (line.size() < 2) continue;
        // 上下トラックの境界を固定してフィットする
        //lineのうち、borderzに最も近いz座標を持つ点を探す
        float mindz = std::numeric_limits<float>::max();
        int mindzIndex = -1;
        for(int i=0; i<line.size(); i++){
            float dz = std::abs(line[i].z - borderz);
            if(dz < mindz){
                mindz = dz;
                mindzIndex = i;
            }
        }
        point fixedpoint = line[mindzIndex];
        Track track = linearFitFixedPoint(line, fixedpoint);
        // 後は一緒        
        MicroTrack microTrack(track.getPoint1(), track.getPoint2());
        microTrack.setLayerID(LayerID);
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2)
        && (microTrack.getPoint1().x != 0 && microTrack.getPoint1().y != 0)
        && (microTrack.getPoint2().x != 0 && microTrack.getPoint2().y != 0 && microTrack.getPoint2().z != 0);
        if(!passed){
            std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        microTracks.push_back(microTrack);
    }

    return microTracks;
}

std::vector<MicroTrack> MicroTrackBuilder::build_candidateLinedetection(const PointCloud& cloud, const PointCloud& candidate_cloud) const {
    std::vector<std::vector<point>> lines = LineDetection_candidatelist(
        cloud, candidate_cloud, cylinderRadius, cylinderHeight, minInliers, voxelSize, cutFunc
    );
    std::vector<MicroTrack> microTracks;


    for (const auto& line : lines) {
        if (line.size() < 2) continue;
        Track track = linearFit(line);

        MicroTrack microTrack(track.getPoint1(), track.getPoint2());
        microTrack.setLayerID(LayerID);
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2)
        && (microTrack.getPoint1().x != 0 && microTrack.getPoint1().y != 0)
        && (microTrack.getPoint2().x != 0 && microTrack.getPoint2().y != 0 && microTrack.getPoint2().z != 0);
        if(!passed){
            std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        microTracks.push_back(microTrack);
    }
    return microTracks;
}


bool Refit(std::vector<MicroTrack>& tracks, float borderz){
    for(int i=0;i<tracks.size();i++){
        MicroTrack track = tracks[i];
        //lineのうち、borderzに最も近いz座標を持つ点を探す
        float mindz = std::numeric_limits<float>::max();
        int mindzIndex = -1;
        std::vector<point> line = track.getPoints();//コピーコンストラクタ
        for(int i=0; i<line.size(); i++){
            float dz = std::abs(line[i].z - borderz);
            if(dz < mindz){
                mindz = dz;
                mindzIndex = i;
            }
        }
        point fixedpoint = line[mindzIndex];
        Track tr = linearFitFixedPoint(line, fixedpoint);
        MicroTrack microTrack(tr.getPoint1(), tr.getPoint2());
        microTrack.setLayerID(track.getLayerID());
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2);
        if(!passed){
            std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        // 置き換え
        tracks[i] = microTrack;
    }
    return true;
}

bool JustRefit(std::vector<MicroTrack>& tracks){
    for(int i = 0;i < tracks.size();i++){
        //シンプルにもう一度フィットを行う
        MicroTrack track = tracks[i];
        std::vector< point> line = track.getPoints();
        Track tr = linearFit(line);
        MicroTrack microTrack(tr.getPoint1(), tr.getPoint2());
        microTrack.setLayerID(track.getLayerID());
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2);
        if(!passed){
            // std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        // 置き換え
        tracks[i] = microTrack;        
    }
    return true;
}



bool Refit_LocalZPeak(std::vector<MicroTrack>& tracks){
    for(auto& mt : tracks){
        std::vector<point>filteredPoints;
        for(int i = 1; i< mt.points.size()-1;i++){
            point prev = mt.points[i-1];
            point curr = mt.points[i];
            point next = mt.points[i+1];
            if(curr.value > prev.value && curr.value > next.value){
                filteredPoints.push_back(curr);
            }
        }
        mt.points = filteredPoints;
    }
    JustRefit(tracks);
    return true;
}

bool Refit_weighted(std::vector<MicroTrack>& tracks, float factor, float standardz){
    for(int i=0;i<tracks.size();i++){
        MicroTrack track = tracks[i];
        //standardzを基準に重みを付与する
        std::vector< point> line = track.getPoints();
        giveWeight(line, factor, standardz);
        Track tr = linearFit_Weighted(line);
        MicroTrack microTrack(tr.getPoint1(), tr.getPoint2());
        microTrack.setLayerID(track.getLayerID());
        microTrack.points = line;
        bool passed = (microTrack.getPoints().size() > 2);
        if(!passed){
            std::cerr << "Warning: MicroTrack with invalid points detected and skipped." << std::endl;
            continue;
        }
        // 置き換え
        tracks[i] = microTrack;
    }
    return true;
}

void saveMicroTracks(const std::vector<MicroTrack>& tracks, const std::string& filename, float globalxoffset, float globalyoffset) {
    TFile* file = TFile::Open(filename.c_str(), "RECREATE");
    if (file->IsZombie()) {
        std::cerr << "Error: Could not open ROOT file for writing: " << filename << std::endl;
        return;
    }

    TTree* tree = new TTree("nt", "MicroTrack data");

    long long rawid = 0;
    float x = 0, y = 0, ax = 0, ay = 0;
    int pl = 0, isg = 0, zone1 = 0, zone2 = 0;
    float x1 = 0, y1 = 0, z1 = 0, x2 = 0, y2 = 0, z2 = 0;
    int layerID = 0;
    float localx = 0, localy = 0;
    int ph = 0, ph1 = 0, ph2 = 0;
    float ax1 = 0, ax2 = 0, ay1 = 0, ay2 = 0;
    int isg1 = 0, isg2 = 0,rawid1 = 0, rawid2 = 0;
    int raw0 = 0, raw1 = 0, raw2 = 0, col1 = 0, col2 = 0;    
    int pos1 = 0, pos2 = 0, row1 = 0, row2 = 0;

    // ---- TClonesArray の準備 ----
    TClonesArray* pointsArray = new TClonesArray("TVector3");
    tree->Branch("points", &pointsArray, 32000, 0);

    tree->Branch("ph", &ph, "ph/I");
    tree->Branch("rawid", &rawid, "rawid/L");
    tree->Branch("pl", &pl, "pl/I");
    tree->Branch("isg", &isg, "isg/I");
    tree->Branch("ax", &ax, "ax/F");
    tree->Branch("ay", &ay, "ay/F");
    tree->Branch("x", &x, "x/F");
    tree->Branch("y", &y, "y/F");
    tree->Branch("localx", &localx, "localx/F");
    tree->Branch("localy", &localy, "localy/F");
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
    // tree->Branch("points_x", &points_x);
    // tree->Branch("points_y", &points_y);
    // tree->Branch("points_z", &points_z);

    for (const auto& track : tracks) {

        pointsArray->Clear("C");  // 前回の Fill の内容をクリア

        ph = static_cast<int>(track.points.size());
        if (ph < 2) continue; // 少なすぎるトラックはスキップ

        auto p1 = track.getPoint1();
        auto p2 = track.getPoint2();

        z1 = p1.z;  x1 = p1.x;  y1 = p1.y;
        z2 = p2.z;  x2 = p2.x;  y2 = p2.y;

        x = 0.5f * (p1.x + p2.x);
        y = 0.5f * (p1.y + p2.y);
        localx = x - globalxoffset;
        localy = y - globalyoffset;

        ax = track.getTx();
        ay = track.getTy();
        layerID = track.getLayerID();

        ph = static_cast<int>(track.points.size());



        // ---- TClonesArray に座標を追加 ----
        for (const auto& pt : track.points) {
            new ((*pointsArray)[pointsArray->GetEntriesFast()]) TVector3(pt.x, pt.y, pt.z);
        }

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

    float x = 0, y = 0, ax = 0, ay = 0, z1 = 0, z2 = 0, x1 = 0, y1 = 0, x2 = 0, y2 = 0;
    int layerID = 0;
    int ph1 = 0;
    // === TClonesArray の受け取り用 ===
    TClonesArray* pointsArray = nullptr;
    
    tree->SetBranchAddress("points", &pointsArray);
    tree->SetBranchAddress("x1", &x1);
    tree->SetBranchAddress("y1", &y1);
    tree->SetBranchAddress("x2", &x2);
    tree->SetBranchAddress("y2", &y2);
    tree->SetBranchAddress("ax", &ax);
    tree->SetBranchAddress("ay", &ay);
    tree->SetBranchAddress("z1", &z1);
    tree->SetBranchAddress("z2", &z2);
    tree->SetBranchAddress("layerID", &layerID);
    tree->SetBranchAddress("ph1", &ph1);

    Long64_t nentries = tree->GetEntries();
    for (Long64_t i = 0; i < nentries; ++i) {
        tree->GetEntry(i);
        int nPoints = pointsArray->GetEntriesFast();
        MicroTrack track({0,x1,y1,z1,0}, ax, ay);
        track.points.reserve(nPoints);
        for (int j = 0; j < nPoints; ++j){
            TVector3* p = (TVector3*) pointsArray->At(j);
            point po;
            po.x = p->x();
            po.y = p->y();
            po.z = p->z();
            track.points.push_back(po);  // コピーして再構成
        }
        // 点列の復元
        tracks.push_back(track);
    }

    file->Close();
    return tracks;
}



float calcDistance(const MicroTrack& tr1, const MicroTrack& tr2, float centerofbase) {
    try {
        // 各直線の端点を取得
        point p1 = tr1.getPointOnTrackByZ(centerofbase);
        point p2 = tr2.getPointOnTrackByZ(centerofbase);

        // X, Y 軸方向の距離を計算
        float dx = p1.x - p2.x;
        float dy = p1.y - p2.y;

        // 3次元距離を計算
        float distance = sqrt(dx * dx + dy * dy);

        if (std::isnan(distance) || std::isinf(distance)) {
            std::cerr << "calcDistance: Invalid distance calculated! dx=" << dx << ", dy=" << dy << std::endl;
            return 0.0; // エラーを示す値を返す
        }

        return distance;
    } catch (const std::exception& e) {
        std::cerr << "Exception in calcDistance: " << e.what() << std::endl;
        return 0.0; // エラーを示す値を返す
    }
}

// 2つの直線 (MicroTrack) 間の角度を計算する関数
float calcAngle(const MicroTrack& tr1, const MicroTrack& tr2) {
    try {
        // 各直線の端点を取得
        point p1_1 = tr1.getPoint1();
        point p1_2 = tr1.getPoint2();
        point p2_1 = tr2.getPoint1();
        point p2_2 = tr2.getPoint2();

        // 方向ベクトルを計算
        float dx1 = p1_2.x - p1_1.x;
        float dy1 = p1_2.y - p1_1.y;
        float dz1 = p1_2.z - p1_1.z;
        float dx2 = p2_2.x - p2_1.x;
        float dy2 = p2_2.y - p2_1.y;
        float dz2 = p2_2.z - p2_1.z;

        // 各ベクトルの長さを計算
        float magnitude1 = sqrt(dx1 * dx1 + dy1 * dy1 + dz1 * dz1);
        float magnitude2 = sqrt(dx2 * dx2 + dy2 * dy2 + dz2 * dz2);
        
        
        if (magnitude1 == 0.0f || magnitude2 == 0.0f) {
            std::cerr << "calcAngle: Zero magnitude detected! magnitude1=" << magnitude1 << ", magnitude2=" << magnitude2 << std::endl;
            // デバッグ情報の出力
        std::cout << "calcAngle: magnitude1=" << magnitude1 << ", magnitude2=" << magnitude2 << std::endl;
        std::cout << "  dx1=" << dx1 << ", dy1=" << dy1 << ", dz1=" << dz1 << std::endl;
        std::cout << "  dx2=" << dx2 << ", dy2=" << dy2 << ", dz2=" << dz2 << std::endl;
        std::cout << "  p2_1.x=" << p2_1.x << ", p2_1.y=" << p2_1.y << ", p2_1.z=" << p2_1.z << std::endl;
        std::cout << "  p2_2.x=" << p2_2.x << ", p2_2.y=" << p2_2.y << ", p2_2.z=" << p2_2.z << std::endl;

            return 0.0; // エラーを示す値を返す
        }

        // 内積を計算
        float dotProduct = dx1 * dx2 + dy1 * dy2 + dz1 * dz2;

        // 角度を計算 (ラジアン)
        float cosTheta = dotProduct / (magnitude1 * magnitude2);

        // if (cosTheta < -1.0f || cosTheta > 1.0f) {
        //     std::cerr << "calcAngle: cosTheta out of range! cosTheta=" << cosTheta << std::endl;
        //     // 丸め誤差などで範囲外になることがあるので、クリップする
        //     cosTheta = std::max(-1.0f, std::min(1.0f, cosTheta));
        // }

        float theta = acos(cosTheta);

        if (std::isnan(theta) || std::isinf(theta)) {
            std::cerr << "calcAngle: Invalid angle calculated! cosTheta=" << cosTheta << std::endl;
            return 0.0f; // エラーを示す値を返す
        }

        return theta;
    } catch (const std::exception& e) {
        std::cerr << "Exception in calcAngle: " << e.what() << std::endl;
        return 0.0f; // エラーを示す値を返す
    }
}

MicroTrack mergeTracks(const MicroTrack& tr1, const MicroTrack& tr2) {
    MicroTrack newTrack;

    try {
        // 点群を結合
        std::vector<point> tr1Points = tr1.getPoints();
        std::vector<point> tr2Points = tr2.getPoints();
        std::vector<point> combinedPoints = tr1Points;
        combinedPoints.insert(combinedPoints.end(), tr2Points.begin(), tr2Points.end());
        // 新しい直線にフィット
        Track fittedTrack = linearFit(combinedPoints);

        // MicroTrack にフィット結果を設定
        newTrack.createTrackFromPoints(fittedTrack.getPoint1(), fittedTrack.getPoint2());
        newTrack.points = combinedPoints;

    } catch (const std::exception& e) {
        std::cerr << "Exception in mergeTracks: " << e.what() << std::endl;
        // エラー処理：空のトラックを返すなどの対応
        return MicroTrack();
    }

    return newTrack;
}


bool merge(std::string algorithm, std::vector<MicroTrack>& input_tracks, double centerofbase, double d_thresh, double th_thresh){
    if(algorithm == mergeAlgorithms[0]){
        std::cout << "No merge algorithm will be done" << std::endl;
        return true;

    }else if(algorithm == mergeAlgorithms[1]){
        return mergeTracksRecursive(input_tracks, centerofbase, d_thresh, th_thresh);

    }else if(algorithm == mergeAlgorithms[2]){
        return mergeTracks2DDistanceIterative(input_tracks, d_thresh);
    }else if(algorithm == mergeAlgorithms[3]){
        return mergeTracksConnection(input_tracks, d_thresh);
    }else{
        std::cerr << "Algorithm " << algorithm << " is not implemented!!" << std::endl;
        std::cout << "Possible algorithms are..." << std::endl;
        for(const auto &alg : mergeAlgorithms){
            std::cout << alg << std::endl;
        }
        return false;
    }
}


bool mergeTracksRecursive(std::vector<MicroTrack>& input_tracks, double centerofbase, double d_thresh, double th_thresh, int recursionLevel) {

    // std::cout << "Starting track merging (recursive), level = " << recursionLevel << std::endl;

    bool merged = false; // マージが行われたかどうか

    // isValid 配列を初期化
    std::vector<bool> isValid(input_tracks.size(), true);

    // 可能なすべての組み合わせを試す
    for (size_t i = 0; i < input_tracks.size(); ++i) {
        //std::cout << "Outer loop i = " << i << ", size = " << input_tracks.size() << std::endl;
        if (!isValid[i]) continue; // 無効なトラックはスキップ

        for (size_t j = i + 1; j < input_tracks.size(); ++j) {
            // std::cout << "  Inner loop j = " << j << ", size = " << input_tracks.size() << std::endl;
            if (!isValid[j]) continue; // 無効なトラックはスキップ

            MicroTrack& tr1 = input_tracks[i];
            MicroTrack& tr2 = input_tracks[j];

            double D = calcDistance(tr1, tr2, centerofbase);
            double Theta = calcAngle(tr1, tr2);

            // calcAngle がエラーを示す値を返した場合、マージをスキップ
            if (Theta == -1.0) {
                std::cerr << "mergeTracksRecursive: Skipping merge due to invalid angle." << std::endl;
                continue;
            }

            // std::cout << "    D = " << D << ", Theta = " << Theta << std::endl;

            if ((D < d_thresh && std::fabs(Theta) < th_thresh) || (D < d_thresh && std::fabs(Theta - 180) < th_thresh)) {
                // std::cout << "Merging tracks " << i << " and " << j << std::endl;
                MicroTrack merged_track = mergeTracks(tr1, tr2);

                // マージされたトラックを無効化
                input_tracks.erase(input_tracks.begin() + j);
                input_tracks.erase(input_tracks.begin() + i); 
                // 新しいトラックを追加
                input_tracks.push_back(merged_track);

                merged = true;
                break; // マージしたら、外側のループを再開
            }
        }
        if (merged) {
            // std::cout << "Outer loop break, merged = true" << std::endl;
            break; // マージしたら、外側のループを再開
        }
        // std::cout << "Outer loop continue, merged = false" << std::endl;
    }

    // マージが行われた場合は、再帰的に呼び出す
    if (merged) {
        // std::cout << "Recursive call to mergeTracksRecursive" << std::endl;
        mergeTracksRecursive(input_tracks, centerofbase, d_thresh, th_thresh, recursionLevel + 1);
    }
    else {
        std::cout << "Track merging complete. " << input_tracks.size() << " tracks remaining." << std::endl;
    }
    return true;
}
bool mergeTracks2DDistanceIterative(std::vector<MicroTrack>& input_tracks, double d_thresh) {
    bool merged = true; // ループ開始のためにtrueに初期化
    while (merged) {
        merged = false; // ループの開始時にfalseにリセット
        std::vector<bool> isValid(input_tracks.size(), true); // ループごとにisValidを初期化

        for (size_t i = 0; i < input_tracks.size(); ++i) {
            if (!isValid[i]) continue;

            for (size_t j = i + 1; j < input_tracks.size(); ++j) {
                if (!isValid[j]) continue;

                MicroTrack& tr1 = input_tracks[i];
                MicroTrack& tr2 = input_tracks[j];
                
                // 同じZ座標に点があるか確認
                bool hasCommonZ = false;
                for (const auto& pt1 : tr1.getPoints()) {
                    for (const auto& pt2 : tr2.getPoints()) {
                        if (std::abs(pt1.z - pt2.z) < 1e-6) {
                            hasCommonZ = true;
                            break;
                        }
                    }
                }
                if (hasCommonZ) break;


                // 重心計算
                point center1 = {0, 0, 0, 0, 0};
                point center2 = {0, 0, 0, 0, 0};
                for (int i = 0;i<tr1.getPoints().size();i++){ 
                    const auto& pt = tr1.getPoints()[i];
                    center1.x += pt.x;
                    center1.y += pt.y;
                    center1.z += pt.z;
                }
                for (int i = 0;i<tr2.getPoints().size();i++){ 
                    const auto& pt = tr2.getPoints()[i];
                    center2.x += pt.x;
                    center2.y += pt.y;
                    center2.z += pt.z;
                }
                center1.x /= tr1.getPoints().size();
                center1.y /= tr1.getPoints().size();
                center1.z /= tr1.getPoints().size();
                center2.x /= tr2.getPoints().size();
                center2.y /= tr2.getPoints().size();
                center2.z /= tr2.getPoints().size();

                // 2次元距離計算
                float dx = center1.x - center2.x;
                float dy = center1.y - center2.y;
                float D = sqrt(dx * dx + dy * dy);

                

                if (D < d_thresh && !hasCommonZ) {
                    MicroTrack merged_track = mergeTracks(tr1, tr2);

                    // input_tracksからtr1とtr2を削除
                    // より効率的な削除方法
                    if (i < j) {
                        input_tracks.erase(input_tracks.begin() + j); // jを先に消す
                        input_tracks.erase(input_tracks.begin() + i);
                    } else {
                        input_tracks.erase(input_tracks.begin() + i);
                        input_tracks.erase(input_tracks.begin() + j);
                    }

                    // 新しいトラックを追加
                    input_tracks.push_back(merged_track);

                    merged = true;
                    break; // 内側のループを抜ける
                }
            }
            if (merged) break; // 外側のループを抜ける
        }
    }

    std::cout << "Track merging complete. " << input_tracks.size() << " tracks remaining." << std::endl;
    return true;
}
//基本は再帰的マージ。しかし、点群の2次元距離を計算して、近いものをマージする
bool mergeTracks2DDistance(std::vector<MicroTrack>& input_tracks, double d_thresh) {
    bool merged = false; // マージが行われたかどうか

    // isValid 配列を初期化
    std::vector<bool> isValid(input_tracks.size(), true);

    // 可能なすべての組み合わせを試す
    for (size_t i = 0; i < input_tracks.size(); ++i) {
        //std::cout << "Outer loop i = " << i << ", size = " << input_tracks.size() << std::endl;
        if (!isValid[i]) continue; // 無効なトラックはスキップ

        for (size_t j = i + 1; j < input_tracks.size(); ++j) {
            // std::cout << "  Inner loop j = " << j << ", size = " << input_tracks.size() << std::endl;
            if (!isValid[j]) continue; // 無効なトラックはスキップ

            MicroTrack& tr1 = input_tracks[i];
            MicroTrack& tr2 = input_tracks[j];

            //それぞれの点群の重心点を計算
            point center1 = {0, 0, 0, 0, 0};
            point center2 = {0, 0, 0, 0, 0};
            for (const auto& pt : tr1.getPoints()) {
                center1.x += pt.x;
                center1.y += pt.y;
                center1.z += pt.z;
            }
            for (const auto& pt : tr2.getPoints()) {
                center2.x += pt.x;
                center2.y += pt.y;
                center2.z += pt.z;
            }
            center1.x /= tr1.getPoints().size();
            center1.y /= tr1.getPoints().size();
            center1.z /= tr1.getPoints().size();
            center2.x /= tr2.getPoints().size();
            center2.y /= tr2.getPoints().size();
            center2.z /= tr2.getPoints().size();

            // 2次元距離を計算
            float dx = center1.x - center2.x;
            float dy = center1.y - center2.y;
            float D = sqrt(dx * dx + dy * dy);

            //さらに、同じZ座標に2つ以上点がある場合は、マージしない
            bool hasCommonZ = false;
            for (const auto& pt1 : tr1.getPoints()) {
                for (const auto& pt2 : tr2.getPoints()) {
                    if (std::abs(pt1.z - pt2.z) < 1e-6) { // Z座標がほぼ等しい
                        hasCommonZ = true;
                        break;
                    }
                }
                if (hasCommonZ) break;
            }
            if (D < d_thresh && !hasCommonZ) {
                // std::cout << "Merging tracks " << i << " and " << j << std::endl;
                MicroTrack merged_track = mergeTracks(tr1, tr2);

                // マージされたトラックを無効化
                input_tracks.erase(input_tracks.begin() + j);
                input_tracks.erase(input_tracks.begin() + i); 
                // 新しいトラックを追加
                input_tracks.push_back(merged_track);

                merged = true;
                break; // マージしたら、外側のループを再開
            }
        }
        if (merged) {
            // std::cout << "Outer loop break, merged = true" << std::endl;
            break; // マージしたら、外側のループを再開
        }
        // std::cout << "Outer loop continue, merged = false" << std::endl;
    }

    // マージが行われた場合は、再帰的に呼び出す
    if (merged) {
        // std::cout << "Recursive call to mergeTracksRecursive" << std::endl;
        mergeTracks2DDistance(input_tracks,d_thresh);
    }
    else {
        std::cout << "Track merging complete. " << input_tracks.size() << " tracks remaining." << std::endl;
    }
    return true;
}

bool mergeTracksConnection(std::vector<MicroTrack> &input_tracks, double d_thresh){
    bool merged = true;
    while (merged) {
        merged = false;
        std::vector<bool> isValid(input_tracks.size(), true);

        for (size_t i = 0; i < input_tracks.size(); ++i) {
            if (!isValid[i]) continue;

            for (size_t j = i + 1; j < input_tracks.size(); ++j) {
                if (!isValid[j]) continue;

                const auto& pts1 = input_tracks[i].getPoints();
                const auto& pts2 = input_tracks[j].getPoints();

                bool hasCommonZ = false;
                for (const auto& pt1 : pts1) {
                    for (const auto& pt2 : pts2) {
                        if (std::abs(pt1.z - pt2.z) < 1e-6) {
                            hasCommonZ = true;
                            goto Z_DONE;
                        }
                    }
                }
                Z_DONE:

                if (hasCommonZ) continue;

                float minz1 = std::numeric_limits<float>::max(), maxz1 = std::numeric_limits<float>::lowest();
                int minz1ID = 0, maxz1ID;
                float minz2 = std::numeric_limits<float>::max(), maxz2 = std::numeric_limits<float>::lowest();
                int minz2ID = 0, maxz2ID;

                for (int id = 0;id < pts1.size();id++) {
                    if (pts1[id].z < minz1) {
                        minz1 = pts1[id].z;
                        minz1ID = id;
                    }
                    if (pts1[id].z > maxz1) {
                        maxz1 = pts1[id].z;
                        maxz1ID = id;
                    }
                }
                for (int id = 0;id < pts2.size();id++) {
                    if (pts2[id].z < minz2) {
                        minz2 = pts2[id].z;
                        minz2ID = id;
                    }
                    if (pts2[id].z > maxz2) {
                        maxz2 = pts2[id].z;
                        maxz2ID = id;
                    }
                }
                float D = std::min(calcDistance(pts1[maxz1ID], pts2[minz2ID]), calcDistance(pts1[minz1ID], pts2[maxz2ID]));

                if (D < d_thresh) {
                    std::cout << "hit" << std::endl;
                    MicroTrack merged_track = mergeTracks(input_tracks[i], input_tracks[j]);
                    isValid[i] = false;
                    isValid[j] = false;
                    input_tracks.push_back(merged_track);
                    merged = true;
                    break;
                }
            }
            if (merged) break;
        }

        // 有効なtrackだけ残す
        std::vector<MicroTrack> newTracks;
        for (size_t k = 0; k < input_tracks.size(); ++k) {
            if (isValid[k]) newTracks.push_back(input_tracks[k]);
        }
        input_tracks = std::move(newTracks);
    }

    std::cout << "Track merging complete. " << input_tracks.size() << " tracks remaining." << std::endl;
    return true;
}



std::vector<MicroTrack> GhostRejection(std::vector<MicroTrack>& input_tracks, float distance_threshold, float angle_threshold) {
    if (input_tracks.empty()) return {};

    // 1. 点数が多い順（信頼度が高い順）にソートする
    std::sort(input_tracks.begin(), input_tracks.end(), [](const MicroTrack& a, const MicroTrack& b) {
        return a.getPoints().size() > b.getPoints().size();
    });

    std::vector<bool> isGhost(input_tracks.size(), false);
    std::vector<MicroTrack> output_tracks;

    for (size_t i = 0; i < input_tracks.size(); ++i) {
        if (isGhost[i]) continue;

        const auto& track_base = input_tracks[i];
        
        // トラックの方向ベクトルと重心を取得（クラスにメソッドがない場合は計算する必要があります）
        // ここでは仮定として、始点(P1)と終点(P2)から計算します。
        // ※MicroTrackの実装に合わせて調整してください
        auto p1_base = track_base.getPointOnTrackByZ(0);
        auto p2_base = track_base.getPointOnTrackByZ(400);

        // ベースの方向ベクトル（正規化推奨）
        float vx_base = p2_base.x - p1_base.x;
        float vy_base = p2_base.y - p1_base.y;
        float vz_base = p2_base.z - p1_base.z; // 3Dの場合
        float len_base = std::sqrt(vx_base*vx_base + vy_base*vy_base + vz_base*vz_base);
        if(len_base > 0){ vx_base/=len_base; vy_base/=len_base; vz_base/=len_base; }

        // ベースの重心（中点）
        float cx_base = (p1_base.x + p2_base.x) / 2.0f;
        float cy_base = (p1_base.y + p2_base.y) / 2.0f;
        float cz_base = (p1_base.z + p2_base.z) / 2.0f;

        for (size_t j = i + 1; j < input_tracks.size(); ++j) {
            if (isGhost[j]) continue;
            

            const auto& track_target = input_tracks[j];
            
            // ターゲットの情報を取得
            auto p1_target = track_target.getPointOnTrackByZ(0);
            auto p2_target = track_target.getPointOnTrackByZ(400);

            // --- 角度判定 (内積を使うと高速で正確) ---
            float vx_target = p2_target.x - p1_target.x;
            float vy_target = p2_target.y - p1_target.y;
            float vz_target = p2_target.z - p1_target.z;
            float len_target = std::sqrt(vx_target*vx_target + vy_target*vy_target + vz_target*vz_target);
            if(len_target > 0){ vx_target/=len_target; vy_target/=len_target; vz_target/=len_target; }

            // 内積 = cos(theta)。 1に近いほど平行。-1に近いほど逆向き平行。
            float dot = vx_base * vx_target + vy_base * vy_target + vz_base * vz_target;
            float angle_diff = std::acos(std::fabs(dot)); // 0 〜 PI/2

            // 閾値チェック（角度）
            if (angle_diff > angle_threshold) continue;


            // --- 距離判定 (重心間の距離、または直線への距離) ---
            // 簡易版: 重心同士の距離で判定
            float cx_target = (p1_target.x + p2_target.x) / 2.0f;
            float cy_target = (p1_target.y + p2_target.y) / 2.0f;
            float cz_target = (p1_target.z + p2_target.z) / 2.0f;

            float dx = cx_base - cx_target;
            float dy = cy_base - cy_target;
            float dz = cz_base - cz_target;
            float dist = std::sqrt(dx*dx + dy*dy + dz*dz);

            // もし「長い直線の一部だけ重なっている」ケースを考慮するなら、
            // 「ターゲットの重心からベース直線への垂直距離」を計算する方が安全です。
            // float perp_dist = ... (外積を使って計算)

            // 閾値チェック（距離）
            if (dist < distance_threshold) {
                // 重複とみなす。
                // 既にソート済みなので、iの方が点数が多い（または同等）。
                // したがって、無条件で j を消せばよい。
                isGhost[j] = true;
            }
        }
    }

    // 出力リスト構築
    output_tracks.reserve(input_tracks.size());
    for (size_t i = 0; i < input_tracks.size(); ++i) {
        if (!isGhost[i]) {
            output_tracks.push_back(input_tracks[i]);
        }
    }

    return output_tracks;
}