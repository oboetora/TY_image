#include "Track/BaseTrack.h"
#include <cmath>
#include <iostream>
#include <TFile.h>
#include <TTree.h>

BaseTrack::BaseTrack(const MicroTrack& top, const MicroTrack& bottom, const point& p1, const point& p2): 
    m_topMicroTrack(top), m_bottomMicroTrack(bottom){
    createTrackFromPoints(p1, p2);
    m_topMicroTrack.setLayerID(TopLayer);
    m_bottomMicroTrack.setLayerID(BottomLayer);
}


std::vector<BaseTrack> BaseTrackBuilder::build(
    const std::vector<MicroTrack>& topTrack,
    const std::vector<MicroTrack>& bottomTrack,
    float topborder,
    float bottomborder,
    float topthickness,
    float bottomthickness
) const {
    std::vector<BaseTrack> baseTracks;
    std::cout << m_minimumPulseHeight << " " << topTrack.size() << " " << bottomTrack.size() << std::endl;
    
    float baseThickness = bottomborder - topborder;
    float topemulator = topthickness;
    float bottomemulator = bottomthickness;
    // Yoshimotoアルゴリズムに基づくペアリング
    for (const auto& topMT : topTrack) {
        point crosspointTop = topMT.getPointOnTrackByZ(topborder);

        // 回転パラメータ計算
        float vx1 = topMT.getTx() * topemulator;
        float vy1 = topMT.getTy() * topemulator;
        float rot = -std::atan2(vy1, vx1);
        float cosr = std::cos(rot);
        float sinr = std::sin(rot);
        float length = std::abs(vx1 * cosr - vy1 * sinr);
        
        float tr1 = vx1 * cosr - vy1 * sinr;
        float tl1 = vx1 * sinr + vy1 * cosr;

        float th_dcr = std::min(m_params.th_pos + length * m_params.rate_pos_radial, m_params.th_pos_radial_max);
        float th_dcl = std::min(m_params.th_pos + length * m_params.rate_pos_lateral, m_params.th_pos_lateral_max);
        float th_dtr = std::min(m_params.th_angle + length * m_params.rate_angle_radial, m_params.th_angle_radial_max);
        float th_dtl = std::min(m_params.th_angle + length * m_params.rate_angle_lateral, m_params.th_angle_lateral_max);

        for (const auto& bottomMT : bottomTrack) {
            point crosspointBottom = bottomMT.getPointOnTrackByZ(bottomborder);

            float vx2 = bottomMT.getTx() * bottomemulator;
            float vy2 = bottomMT.getTy() * bottomemulator;

            float tr2 = vx2 * cosr - vy2 * sinr;
            float tl2 = vx2 * sinr + vy2 * cosr;

            // 上端
            float dcr_top = (crosspointBottom.x - crosspointTop.x) * cosr - (crosspointBottom.y - crosspointTop.y) * sinr;
            float dcl_top = (crosspointBottom.x - crosspointTop.x) * sinr + (crosspointBottom.y - crosspointTop.y) * cosr;

            // 下端
            point crosspointTop_bottom = topMT.getPointOnTrackByZ(bottomborder);
            point crosspointBottom_bottom = bottomMT.getPointOnTrackByZ(bottomborder);
            float dcr_bottom = (crosspointBottom_bottom.x - crosspointTop_bottom.x) * cosr - (crosspointBottom_bottom.y - crosspointTop_bottom.y) * sinr;
            float dcl_bottom = (crosspointBottom_bottom.x - crosspointTop_bottom.x) * sinr + (crosspointBottom_bottom.y - crosspointTop_bottom.y) * cosr;

            bool passed =
                ((std::abs(dcr_top) <= th_dcr && std::abs(dcl_top) <= th_dcl &&
                 std::abs(tr2 - tr1) <= th_dtr && std::abs(tl2 - tl1) <= th_dtl) ||
                (std::abs(dcr_bottom) <= th_dcr && std::abs(dcl_bottom) <= th_dcl &&
                 std::abs(tr2 - tr1) <= th_dtr && std::abs(tl2 - tl1) <= th_dtl)) &&
                (topMT.getPoints().size() + bottomMT.getPoints().size() > m_minimumPulseHeight);

            if (passed) {
                point p1 = topMT.getPointOnTrackByZ(topborder);
                point p2 = bottomMT.getPointOnTrackByZ(bottomborder);
                BaseTrack baseTrack(topMT, bottomMT, p1, p2);
                baseTrack.setBottomLayerTopSurf(bottomborder);
                baseTrack.setTopLayerBottomSurf(topborder);
                baseTracks.push_back(baseTrack);
            }
        }
    }

    return baseTracks;
}
#include <omp.h>
#include <vector>
#include <cmath>
#include <algorithm>

std::vector<BaseTrack> BaseTrackBuilder::build_universal(
    const std::vector<MicroTrack>& topTrack,
    const std::vector<MicroTrack>& bottomTrack,
    float topborder,
    float bottomborder,
    float topthickness,
    float bottomthickness
) const {
    std::vector<BaseTrack> baseTracks;
    float zMid = (topborder + bottomborder) * 0.5f;

    auto score = [&](const MicroTrack& T, const MicroTrack& B,float topemulator, float bottomemulator, float z) {
        float vx1 = T.getTx() * topemulator;
        float vy1 = T.getTy() * topemulator;
        float rot = -std::atan2(vy1, vx1);
        float cosr = std::cos(rot);
        float sinr = std::sin(rot);
        float length = std::abs(vx1 * cosr - vy1 * sinr);

        float tr1 = vx1 * cosr - vy1 * sinr;
        float tl1 = vx1 * sinr + vy1 * cosr;
        float th_dcr = std::min(m_params.th_pos + length * m_params.rate_pos_radial, m_params.th_pos_radial_max);
        float th_dcl = std::min(m_params.th_pos + length * m_params.rate_pos_lateral, m_params.th_pos_lateral_max);
        float th_dtr = std::min(m_params.th_angle + length * m_params.rate_angle_radial, m_params.th_angle_radial_max);
        float th_dtl = std::min(m_params.th_angle + length * m_params.rate_angle_lateral, m_params.th_angle_lateral_max);
        
        float vx2 = B.getTx() * bottomemulator;
        float vy2 = B.getTy() * bottomemulator;

        float tr2 = vx2 * cosr - vy2 * sinr;
        float tl2 = vx2 * sinr + vy2 * cosr;

        point pT = T.getPointOnTrackByZ(z);
        point pB = B.getPointOnTrackByZ(z);

        float dx = pT.x - pB.x;
        float dy = pT.y - pB.y;
        float dcr = dx * cosr - dy * sinr;
        float dcl = dx * sinr + dy * cosr;

        float dtr = tr2 - tr1;
        float dtl = tl2 - tl1;

        float s_dist = std::exp(-(dcr*dcr)/(2*th_dcr*th_dcr)
                                -(dcl*dcl)/(2*th_dcl*th_dcl));
        float s_angle = std::exp(-(dtr*dtr)/(2*th_dtr*th_dtr)
                                    -(dtl*dtl)/(2*th_dtl*th_dtl));
        return s_dist * s_angle;
    };

    const float scoreThreshold = 0.01f;

    // スレッドごとに局所ベクターを作る
    std::vector<std::vector<BaseTrack>> localTracks(omp_get_max_threads());

    #pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < bottomTrack.size(); ++i) {
        const auto& B = bottomTrack[i];
        int tid = omp_get_thread_num();
        for (const auto& T : topTrack) {

            float s1 = score(T, B, topthickness, bottomthickness, bottomborder);
            float s2 = score(B, T, bottomthickness, topthickness, topborder);

            float s = std::min(s1, s2);
            if (s >= scoreThreshold && 
                (T.getPoints().size() + B.getPoints().size() >= m_minimumPulseHeight)) {

                point pTop = T.getPointOnTrackByZ(topborder);
                point pBottom = B.getPointOnTrackByZ(bottomborder);
                BaseTrack baseTrack(T, B, pTop, pBottom);
                baseTrack.setBottomLayerTopSurf(bottomborder);
                baseTrack.setTopLayerBottomSurf(topborder);
                baseTrack.setBottomThickness(bottomthickness);
                baseTrack.setTopThickness(topthickness);
                localTracks[tid].emplace_back(baseTrack);
            }
        }
    }

    // スレッドごとの結果を結合
    for (auto& vec : localTracks) {
        baseTracks.insert(baseTracks.end(),
                          std::make_move_iterator(vec.begin()),
                          std::make_move_iterator(vec.end()));
    }

    return baseTracks;
}


std::vector<BaseTrack> BaseTrackBuilder::build_bottombase(
    const std::vector<MicroTrack>& topTrack,
    const std::vector<MicroTrack>& bottomTrack,
    float topborder,
    float bottomborder
) const {
    std::vector<BaseTrack> baseTracks;
    std::cout << m_minimumPulseHeight << " " << topTrack.size() << " " << bottomTrack.size() << std::endl;
    
    float baseThickness = bottomborder - topborder;

    // Yoshimotoアルゴリズムに基づくペアリング
    for (const auto& bottomMT : bottomTrack) {
        point crosspointBottom = bottomMT.getPointOnTrackByZ(bottomborder);

        float vx2 = bottomMT.getTx() * m_params.emu;
        float vy2 = bottomMT.getTy() * m_params.emu;
        float rot = -std::atan2(vy2, vx2); // ← bottomベースに回転
        float cosr = std::cos(rot);
        float sinr = std::sin(rot);
        float length = std::abs(vx2 * cosr - vy2 * sinr); // ← bottomベースで距離

        float tr2 = vx2 * cosr - vy2 * sinr;
        float tl2 = vx2 * sinr + vy2 * cosr;

        float th_dcr = std::min(m_params.th_pos + length * m_params.rate_pos_radial, m_params.th_pos_radial_max);
        float th_dcl = std::min(m_params.th_pos + length * m_params.rate_pos_lateral, m_params.th_pos_lateral_max);
        float th_dtr = std::min(m_params.th_angle + length * m_params.rate_angle_radial, m_params.th_angle_radial_max);
        float th_dtl = std::min(m_params.th_angle + length * m_params.rate_angle_lateral, m_params.th_angle_lateral_max);

        for (const auto& topMT : topTrack) {
            point crosspointTop = topMT.getPointOnTrackByZ(topborder);

            float vx1 = topMT.getTx() * m_params.emu;
            float vy1 = topMT.getTy() * m_params.emu;

            float tr1 = vx1 * cosr - vy1 * sinr;
            float tl1 = vx1 * sinr + vy1 * cosr;

            // crosspointの比較（bottom基準）
            float dcr_top = (crosspointTop.x - crosspointBottom.x) * cosr - (crosspointTop.y - crosspointBottom.y) * sinr;
            float dcl_top = (crosspointTop.x - crosspointBottom.x) * sinr + (crosspointTop.y - crosspointBottom.y) * cosr;

            point crosspointBottom_top = bottomMT.getPointOnTrackByZ(topborder);
            point crosspointTop_top = topMT.getPointOnTrackByZ(topborder);

            float dcr_bottom = (crosspointTop_top.x - crosspointBottom_top.x) * cosr - (crosspointTop_top.y - crosspointBottom_top.y) * sinr;
            float dcl_bottom = (crosspointTop_top.x - crosspointBottom_top.x) * sinr + (crosspointTop_top.y - crosspointBottom_top.y) * cosr;

            bool passed =
                ((std::abs(dcr_top) <= th_dcr && std::abs(dcl_top) <= th_dcl &&
                std::abs(tr1 - tr2) <= th_dtr && std::abs(tl1 - tl2) <= th_dtl) ||
                (std::abs(dcr_bottom) <= th_dcr && std::abs(dcl_bottom) <= th_dcl &&
                std::abs(tr1 - tr2) <= th_dtr && std::abs(tl1 - tl2) <= th_dtl)) &&
                (topMT.getPoints().size() + bottomMT.getPoints().size() > m_minimumPulseHeight);

            if (passed) {
                point p1 = topMT.getPointOnTrackByZ(topborder);
                point p2 = bottomMT.getPointOnTrackByZ(bottomborder);
                BaseTrack baseTrack(topMT, bottomMT, p1, p2);
                baseTracks.push_back(baseTrack);
            }
        }
    }

    return baseTracks;
}


void saveBaseTracksToNtuple(const std::vector<BaseTrack>& baseTracks, const std::string& filename, float globalxoffset, float globalyoffset) {
    TFile* file = TFile::Open(filename.c_str(), "RECREATE");
    if (file == nullptr || file->IsZombie()) {
        std::cerr << "Error: Could not open ROOT file for writing: " << filename << std::endl;
        return;
    }
    file->cd();
    TTree* tree = new TTree("nt", "BaseTrack data in Ntuple format");

    // ブランチの定義
    long long rawid;     // bt.id
    float x, y, ax, ay;   // bt.p (x, y), bt.d (ax, ay)
    int ph;
    int pl, isg, ph1;     // mt1.id, isg1, mt1.points.size()
    float ax1, ay1, x1, y1, z1; // mt1.ax, mt1.ay, mt1.x, mt1.y, mt1.z
    int pos1, col1, row1, zone1, isg1; // ダミー
    long long rawid1;    // mt1.id
    int ph2;          // mt2.points.size()
    float ax2, ay2, x2, y2, z2; // mt2.ax, mt2.ay, mt2.x, mt2.y, mt2.z
    int pos2, col2, row2, zone2, isg2; // ダミー
    long long rawid2;    // mt2.id
	float crossx1, crossy1, crossz1, crossx2, crossy2, crossz2;
	float toplayerbottomsurf, bottomlayertopsurf, zoffset, topthickness, bottomthickness;
    float localx,localy,localz;
    int viewid;
    float localaxpeak, localaypeak;

	std::vector<float> points_x1, points_y1, points_z1;
	std::vector<float> points_x2, points_y2, points_z2;

    // ブランチのアドレスを設定
    tree->Branch("rawid", &rawid, "rawid/L");
    tree->Branch("pl", &pl, "pl/I");
    tree->Branch("isg", &isg, "isg/I");
    tree->Branch("ax", &ax, "ax/F");
    tree->Branch("ay", &ay, "ay/F");
    tree->Branch("x", &x, "x/F");
    tree->Branch("y", &y, "y/F");
    tree->Branch("ph", &ph, "ph/I");
	tree->Branch("crossx1", &crossx1, "crossx1/F");
	tree->Branch("crossy1", &crossy1, "crossy1/F");
	tree->Branch("crossz1", &crossz1, "crossz1/F");
	tree->Branch("crossx2", &crossx2, "crossx2/F");
	tree->Branch("crossy2", &crossy2, "crossy2/F");
	tree->Branch("crossz2", &crossz2, "crossz2/F");
    tree->Branch("ph1", &ph1, "ph1/I");
    tree->Branch("ax1", &ax1, "ax1/F");
    tree->Branch("ay1", &ay1, "ay1/F");
    tree->Branch("x1", &x1, "x1/F");
    tree->Branch("y1", &y1, "y1/F");
    tree->Branch("z1", &z1, "z1/F");
    tree->Branch("pos1", &pos1, "pos1/I");
    tree->Branch("col1", &col1, "col1/I");
    tree->Branch("row1", &row1, "row1/I");
    tree->Branch("zone1", &zone1, "zone1/I");
    tree->Branch("isg1", &isg1, "isg1/I");
    tree->Branch("rawid1", &rawid1, "rawid1/L");
    tree->Branch("ph2", &ph2, "ph2/I");
    tree->Branch("ax2", &ax2, "ax2/F");
    tree->Branch("ay2", &ay2, "ay2/F");
    tree->Branch("x2", &x2, "x2/F");
    tree->Branch("y2", &y2, "y2/F");
    tree->Branch("z2", &z2, "z2/F");
    tree->Branch("pos2", &pos2, "pos2/I");
    tree->Branch("col2", &col2, "col2/I");
    tree->Branch("row2", &row2, "row2/I");
    tree->Branch("zone2", &zone2, "zone2/I");
    tree->Branch("isg2", &isg2, "isg2/I");
    tree->Branch("rawid2", &rawid2, "rawid2/L");
	tree->Branch("points_x1", &points_x1);
	tree->Branch("points_y1", &points_y1);
	tree->Branch("points_z1", &points_z1);
	tree->Branch("points_x2", &points_x2);
	tree->Branch("points_y2", &points_y2);
	tree->Branch("points_z2", &points_z2);
	tree->Branch("toplayerbottomsurf", &toplayerbottomsurf, "toplayerbottomsurf/F");
	tree->Branch("bottomlayertopsurf", &bottomlayertopsurf, "bottomlayertopsurf/F");
    tree->Branch("topthickness", &topthickness, "topthickness/F");
    tree->Branch("bottomthickness", &bottomthickness, "bottomthickness/F");
	tree->Branch("zoffset", &zoffset);
    tree->Branch("localx", &localx, "localx/F");
    tree->Branch("localy", &localy, "localy/F");
    tree->Branch("viewid", &viewid, "viewid/I");
    tree->Branch("localaxpeak", &localaxpeak, "localaxpeak/F");
    tree->Branch("localaypeak", &localaypeak, "localaypeak/F");

    // ダミー変数の初期化
    pl = 0; pos1 = 0; col1 = 0; row1 = 0; zone1 = 0; isg1 = 0;
    pos2 = 0; col2 = 0; row2 = 0; zone2 = 0; isg2 = 0;

    // BaseTrackデータをNtupleに追加
    for (const auto& baseTrack : baseTracks) {
        MicroTrack mt1 = baseTrack.getTopMicroTrack();
        MicroTrack mt2 = baseTrack.getBottomMicroTrack();
        viewid = baseTrack.getviewid();
        // ベーストラック（bt）の情報を書き込む
        rawid = 0;
        x = (baseTrack.getPoint1().x + baseTrack.getPoint2().x) / 2;
        y = (baseTrack.getPoint1().y + baseTrack.getPoint2().y) / 2;
        localx = x - globalxoffset;
        localy = y - globalyoffset;
        ax = baseTrack.getTx();
        ay = baseTrack.getTy();
        toplayerbottomsurf = baseTrack.getTopLayerBottomSurf();
        bottomlayertopsurf = baseTrack.getBottomLayerTopSurf();
        topthickness = baseTrack.getTopThickness();
        bottomthickness = baseTrack.getBottomThickness();
        ph = baseTrack.getTopMicroTrack().getPoints().size() + baseTrack.getBottomMicroTrack().getPoints().size();
        crossx1 = baseTrack.getPoint1().x;
        crossy1 = baseTrack.getPoint1().y;
        crossz1 = baseTrack.getPoint1().z;
        crossx2 = baseTrack.getPoint2().x;
        crossy2 = baseTrack.getPoint2().y;
        crossz2 = baseTrack.getPoint2().z;
        localaxpeak = baseTrack.getlocalaxpeak();
        localaypeak = baseTrack.getlocalaypeak();

		points_x1.clear();
		points_y1.clear();
		points_z1.clear();
		points_x2.clear();
		points_y2.clear();
		points_z2.clear();

		for (int i = 0;i < baseTrack.getTopMicroTrack().getPoints().size(); ++i) {
			points_x1.push_back(baseTrack.getTopMicroTrack().getPoints()[i].x);
			points_y1.push_back(baseTrack.getTopMicroTrack().getPoints()[i].y);
			points_z1.push_back(baseTrack.getTopMicroTrack().getPoints()[i].z);
		}
		for (int i = 0;i < baseTrack.getBottomMicroTrack().getPoints().size(); ++i) {
			points_x2.push_back(baseTrack.getBottomMicroTrack().getPoints()[i].x);
			points_y2.push_back(baseTrack.getBottomMicroTrack().getPoints()[i].y);
			points_z2.push_back(baseTrack.getBottomMicroTrack().getPoints()[i].z);
		}


        // mt.firstの情報を書き込む
        rawid1 = 0;
        ph1 = baseTrack.getTopMicroTrack().getPoints().size();
        ax1 = baseTrack.getTopMicroTrack().getTx();
        ay1 = baseTrack.getTopMicroTrack().getTy();
        x1 = baseTrack.getPoint1().x;
        y1 = baseTrack.getPoint1().y;
        z1 = baseTrack.getPoint1().z;
		isg = 0; //ダミー
        // mt.secondの情報を書き込む
        rawid2 = 0;
        ph2 = baseTrack.getBottomMicroTrack().getPoints().size();
        ax2 = baseTrack.getBottomMicroTrack().getTx();
        ay2 = baseTrack.getBottomMicroTrack().getTy();
        x2 = baseTrack.getPoint2().x;
        y2 = baseTrack.getPoint2().y;
        z2 = baseTrack.getPoint2().z;

        tree->Fill();
    }

    tree->Write();
    file->Close();
    delete file;
    std::cout << "BaseTracks saved to Ntuple in ROOT file: " << filename << std::endl;
}

void saveBaseTracksToNtuple(const std::vector<BaseTrack>& baseTracks, const std::string& filename) {
    TFile* file = TFile::Open(filename.c_str(), "RECREATE");
    if (file == nullptr || file->IsZombie()) {
        std::cerr << "Error: Could not open ROOT file for writing: " << filename << std::endl;
        return;
    }
    file->cd();

    TTree* tree = new TTree("nt", "BaseTrack data in Ntuple format");

    // ブランチの定義
    long long rawid;     // bt.id
    float x, y, ax, ay;   // bt.p (x, y), bt.d (ax, ay)
    int ph;
    int pl, isg, ph1;     // mt1.id, isg1, mt1.points.size()
    float ax1, ay1, x1, y1, z1; // mt1.ax, mt1.ay, mt1.x, mt1.y, mt1.z
    int pos1, col1, row1, zone1, isg1; // ダミー
    long long rawid1;    // mt1.id
    int ph2;          // mt2.points.size()
    float ax2, ay2, x2, y2, z2; // mt2.ax, mt2.ay, mt2.x, mt2.y, mt2.z
    int pos2, col2, row2, zone2, isg2; // ダミー
    long long rawid2;    // mt2.id
	float crossx1, crossy1, crossz1, crossx2, crossy2, crossz2;
	float toplayerbottomsurf, bottomlayertopsurf, zoffset, topthickness, bottomthickness;
    float localx,localy,localz;
    float localaxpeak, localaypeak;
    int viewid;

	std::vector<float> points_x1, points_y1, points_z1;
	std::vector<float> points_x2, points_y2, points_z2;

    // ブランチのアドレスを設定
    tree->Branch("localaxpeak", &localaxpeak, "localaxpeak/F");
    tree->Branch("localaypeak", &localaypeak, "localaypeak/F");
    tree->Branch("rawid", &rawid, "rawid/L");
    tree->Branch("pl", &pl, "pl/I");
    tree->Branch("isg", &isg, "isg/I");
    tree->Branch("ax", &ax, "ax/F");
    tree->Branch("ay", &ay, "ay/F");
    tree->Branch("x", &x, "x/F");
    tree->Branch("y", &y, "y/F");
    tree->Branch("ph", &ph, "ph/I");
	tree->Branch("crossx1", &crossx1, "crossx1/F");
	tree->Branch("crossy1", &crossy1, "crossy1/F");
	tree->Branch("crossz1", &crossz1, "crossz1/F");
	tree->Branch("crossx2", &crossx2, "crossx2/F");
	tree->Branch("crossy2", &crossy2, "crossy2/F");
	tree->Branch("crossz2", &crossz2, "crossz2/F");
    tree->Branch("ph1", &ph1, "ph1/I");
    tree->Branch("ax1", &ax1, "ax1/F");
    tree->Branch("ay1", &ay1, "ay1/F");
    tree->Branch("x1", &x1, "x1/F");
    tree->Branch("y1", &y1, "y1/F");
    tree->Branch("z1", &z1, "z1/F");
    tree->Branch("pos1", &pos1, "pos1/I");
    tree->Branch("col1", &col1, "col1/I");
    tree->Branch("row1", &row1, "row1/I");
    tree->Branch("zone1", &zone1, "zone1/I");
    tree->Branch("isg1", &isg1, "isg1/I");
    tree->Branch("rawid1", &rawid1, "rawid1/L");
    tree->Branch("ph2", &ph2, "ph2/I");
    tree->Branch("ax2", &ax2, "ax2/F");
    tree->Branch("ay2", &ay2, "ay2/F");
    tree->Branch("x2", &x2, "x2/F");
    tree->Branch("y2", &y2, "y2/F");
    tree->Branch("z2", &z2, "z2/F");
    tree->Branch("pos2", &pos2, "pos2/I");
    tree->Branch("col2", &col2, "col2/I");
    tree->Branch("row2", &row2, "row2/I");
    tree->Branch("zone2", &zone2, "zone2/I");
    tree->Branch("isg2", &isg2, "isg2/I");
    tree->Branch("rawid2", &rawid2, "rawid2/L");
	tree->Branch("points_x1", &points_x1);
	tree->Branch("points_y1", &points_y1);
	tree->Branch("points_z1", &points_z1);
	tree->Branch("points_x2", &points_x2);
	tree->Branch("points_y2", &points_y2);
	tree->Branch("points_z2", &points_z2);
	tree->Branch("toplayerbottomsurf", &toplayerbottomsurf, "toplayerbottomsurf/F");
	tree->Branch("bottomlayertopsurf", &bottomlayertopsurf, "bottomlayertopsurf/F");
    tree->Branch("topthickness", &topthickness, "topthickness/F");
    tree->Branch("bottomthickness", &bottomthickness, "bottomthickness/F");
	tree->Branch("zoffset", &zoffset);
    tree->Branch("localx", &localx, "localx/F");
    tree->Branch("localy", &localy, "localy/F");
    tree->Branch("viewid", &viewid, "viewid/I");
    

    // ダミー変数の初期化
    pl = 0; pos1 = 0; col1 = 0; row1 = 0; zone1 = 0; isg1 = 0;
    pos2 = 0; col2 = 0; row2 = 0; zone2 = 0; isg2 = 0;

    // BaseTrackデータをNtupleに追加
    for (const auto& baseTrack : baseTracks) {
        MicroTrack mt1 = baseTrack.getTopMicroTrack();
        MicroTrack mt2 = baseTrack.getBottomMicroTrack();
        viewid = baseTrack.getviewid();
        // ベーストラック（bt）の情報を書き込む
        rawid = 0;
        x = (baseTrack.getPoint1().x + baseTrack.getPoint2().x) / 2;
        y = (baseTrack.getPoint1().y + baseTrack.getPoint2().y) / 2;
        localx = baseTrack.getlocalx();
        localy = baseTrack.getlocaly();
        ax = baseTrack.getTx();
        ay = baseTrack.getTy();
        toplayerbottomsurf = baseTrack.getTopLayerBottomSurf();
        bottomlayertopsurf = baseTrack.getBottomLayerTopSurf();
        topthickness = baseTrack.getTopThickness();
        bottomthickness = baseTrack.getBottomThickness();
        ph = baseTrack.getTopMicroTrack().getPoints().size() + baseTrack.getBottomMicroTrack().getPoints().size();
        crossx1 = baseTrack.getPoint1().x;
        crossy1 = baseTrack.getPoint1().y;
        crossz1 = baseTrack.getPoint1().z;
        crossx2 = baseTrack.getPoint2().x;
        crossy2 = baseTrack.getPoint2().y;
        crossz2 = baseTrack.getPoint2().z;
        localaxpeak = baseTrack.getlocalaxpeak();
        localaypeak = baseTrack.getlocalaypeak();

		points_x1.clear();
		points_y1.clear();
		points_z1.clear();
		points_x2.clear();
		points_y2.clear();
		points_z2.clear();

		for (int i = 0;i < baseTrack.getTopMicroTrack().getPoints().size(); ++i) {
			points_x1.push_back(baseTrack.getTopMicroTrack().getPoints()[i].x);
			points_y1.push_back(baseTrack.getTopMicroTrack().getPoints()[i].y);
			points_z1.push_back(baseTrack.getTopMicroTrack().getPoints()[i].z);
		}
		for (int i = 0;i < baseTrack.getBottomMicroTrack().getPoints().size(); ++i) {
			points_x2.push_back(baseTrack.getBottomMicroTrack().getPoints()[i].x);
			points_y2.push_back(baseTrack.getBottomMicroTrack().getPoints()[i].y);
			points_z2.push_back(baseTrack.getBottomMicroTrack().getPoints()[i].z);
		}


        // mt.firstの情報を書き込む
        rawid1 = 0;
        ph1 = baseTrack.getTopMicroTrack().getPoints().size();
        ax1 = baseTrack.getTopMicroTrack().getTx();
        ay1 = baseTrack.getTopMicroTrack().getTy();
        x1 = baseTrack.getPoint1().x;
        y1 = baseTrack.getPoint1().y;
        z1 = baseTrack.getPoint1().z;
		isg = 0; //ダミー
        // mt.secondの情報を書き込む
        rawid2 = 0;
        ph2 = baseTrack.getBottomMicroTrack().getPoints().size();
        ax2 = baseTrack.getBottomMicroTrack().getTx();
        ay2 = baseTrack.getBottomMicroTrack().getTy();
        x2 = baseTrack.getPoint2().x;
        y2 = baseTrack.getPoint2().y;
        z2 = baseTrack.getPoint2().z;

        tree->Fill();
    }

    tree->Write();
    file->Close();
    delete file;
    std::cout << "BaseTracks saved to Ntuple in ROOT file: " << filename << std::endl;
}


std::vector<BaseTrack> loadBaseTracksFromNtuple(const std::string& filename) {
    std::vector<BaseTrack> baseTracks;

    TFile* file = TFile::Open(filename.c_str(), "READ");
    if (file == nullptr || file->IsZombie()) {
        std::cerr << "Error: Could not open ROOT file for reading: " << filename << std::endl;
        return baseTracks;
    }

    TTree* tree = (TTree*)file->Get("nt");
    if (tree == nullptr) {
        std::cerr << "Error: Could not find TTree named 'nt' in file: " << filename << std::endl;
        file->Close();
        delete file;
        return baseTracks;
    }

    // ブランチ変数の定義
    long long rawid;
    float x, y, ax, ay;
    int pl, isg, ph1;
    float ax1, ay1, x1, y1, z1;
    int pos1, col1, row1, zone1, isg1;
    long long rawid1;
    int ph2;
    float ax2, ay2, x2, y2, z2;
    int pos2, col2, row2, zone2, isg2;
    long long rawid2;
	float crossx1, crossy1, crossz1, crossx2, crossy2, crossz2;
	float toplayerbottomsurf, bottomlayertopsurf, zoffset;
    float topthickness, bottomthickness, localx, localy;
    int viewid;
	std::vector<float> points_x1, points_y1, points_z1; 
    std::vector<float>* ptrx1 = &points_x1;
    std::vector<float>* ptry1 = &points_y1;
    std::vector<float>* ptrz1 = &points_z1;
	std::vector<float> points_x2, points_y2, points_z2;
    std::vector<float>* ptrx2 = &points_x2;
    std::vector<float>* ptry2 = &points_y2;
    std::vector<float>* ptrz2 = &points_z2;

    // ブランチのアドレスを設定
    tree->SetBranchAddress("rawid", &rawid);
    tree->SetBranchAddress("pl", &pl);
    tree->SetBranchAddress("isg", &isg);
    tree->SetBranchAddress("ax", &ax);
    tree->SetBranchAddress("ay", &ay);
    tree->SetBranchAddress("x", &x);
    tree->SetBranchAddress("y", &y);
	tree->SetBranchAddress("crossx1", &crossx1);
	tree->SetBranchAddress("crossy1", &crossy1);
	tree->SetBranchAddress("crossz1", &crossz1);
	tree->SetBranchAddress("crossx2", &crossx2);
	tree->SetBranchAddress("crossy2", &crossy2);
	tree->SetBranchAddress("crossz2", &crossz2);
    tree->SetBranchAddress("ph1", &ph1);
    tree->SetBranchAddress("ax1", &ax1);
    tree->SetBranchAddress("ay1", &ay1);
    tree->SetBranchAddress("x1", &x1);
    tree->SetBranchAddress("y1", &y1);
    tree->SetBranchAddress("z1", &z1);
    tree->SetBranchAddress("pos1", &pos1);
    tree->SetBranchAddress("col1", &col1);
    tree->SetBranchAddress("row1", &row1);
    tree->SetBranchAddress("zone1", &zone1);
    tree->SetBranchAddress("isg1", &isg1);
    tree->SetBranchAddress("rawid1", &rawid1);
    tree->SetBranchAddress("ph2", &ph2);
    tree->SetBranchAddress("ax2", &ax2);
    tree->SetBranchAddress("ay2", &ay2);
    tree->SetBranchAddress("x2", &x2);
    tree->SetBranchAddress("y2", &y2);
    tree->SetBranchAddress("z2", &z2);
    tree->SetBranchAddress("pos2", &pos2);
    tree->SetBranchAddress("col2", &col2);
    tree->SetBranchAddress("row2", &row2);
    tree->SetBranchAddress("zone2", &zone2);
    tree->SetBranchAddress("isg2", &isg2);
    tree->SetBranchAddress("rawid2", &rawid2);
	tree->SetBranchAddress("points_x1", &ptrx1);
	tree->SetBranchAddress("points_y1", &ptry1);
	tree->SetBranchAddress("points_z1", &ptrz1);
	tree->SetBranchAddress("points_x2", &ptrx2);
	tree->SetBranchAddress("points_y2", &ptry2);
	tree->SetBranchAddress("points_z2", &ptrz2);
	tree->SetBranchAddress("toplayerbottomsurf", &toplayerbottomsurf);
	tree->SetBranchAddress("bottomlayertopsurf", &bottomlayertopsurf);
	tree->SetBranchAddress("zoffset", &zoffset);
    tree->SetBranchAddress("topthickness", &topthickness);
    tree->SetBranchAddress("bottomthickness", &bottomthickness);
    tree->SetBranchAddress("localx", &localx);
    tree->SetBranchAddress("localy", &localy);
    tree->SetBranchAddress("viewid", &viewid);


    // エントリーをループ
    Long64_t nentries = tree->GetEntriesFast();
    for (Long64_t i = 0; i < nentries; ++i) {
        tree->GetEntry(i);

        // データの使用
        MicroTrack topMicroTrack({0, x1, y1, z1, 0.0f}, ax1, ay1);
        MicroTrack bottomMicroTrack({1, x2, y2, z2, 0.0f}, ax2, ay2);

		//点の情報の代入
		std::vector<point> points1;
		std::vector<point> points2;

		for (size_t j = 0; j < points_x1.size(); ++j) {
			point p;
			p.x = points_x1[j];
			p.y = points_y1[j];
			p.z = points_z1[j];
			points1.push_back(p);
		}
		for (size_t j = 0; j < points_x2.size(); ++j) {
			point p;
			p.x = points_x2[j];
			p.y = points_y2[j];
			p.z = points_z2[j];
			points2.push_back(p);
		}

        topMicroTrack.points = points1;
        bottomMicroTrack.points = points2;

        
        point p1 = {0, x1, y1, z1, 0.0f};
        point p2 = {1, x2, y2, z2, 0.0f};
		//BaseTrackの作成
        BaseTrack baseTrack(topMicroTrack, bottomMicroTrack, p1, p2);
        baseTrack.setTopLayerBottomSurf(toplayerbottomsurf);
        baseTrack.setBottomLayerTopSurf(bottomlayertopsurf);
        baseTrack.setTopThickness(topthickness);
        baseTrack.setBottomThickness(bottomthickness);
        baseTrack.setviewid(viewid);
        baseTrack.setlocalxy(localx, localy);

        baseTracks.push_back(baseTrack);
    }

    file->Close();
    delete file;

    std::cout << "BaseTracks loaded from Ntuple in ROOT file: " << filename << std::endl;
    return baseTracks;
}