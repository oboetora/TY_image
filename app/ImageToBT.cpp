#include "cxxopts.hpp"
#include "utility.h"
#include "SimpleConfig.h"
#include "function.h"

#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"
#include "Image/RawIOFast.h"

#include "FlatField/FlatField.h"

#include "Cluster/Cluster.h"
#include "Cluster/Clustering.h"

#include "SurfaceDetection/SurfaceDetection.h"
#include "ClusterToPointCloud/ClusterToPointCloud.h"    

#include "PointCloud/PointCloud.h"

#include "Track/Track.h"
#include "Track/Tracking.h"
#include "Track/MicroTrack.h"
#include "Track/BaseTrack.h"

#include "NR3/NRMatrix.h"

#include "FFT/CudaConvolutionManipulator.h"
#include "FFT/CuFFTWrapper.h"
#include "Image/CUImageND.h"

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


#define NOMINMAX
#define byte win_byte 

#include <windows.h>
#include <psapi.h>
#include <iostream>

#define _CRTDBG_MAP_ALLOC
#include <cstdlib>
#include <crtdbg.h>

#define Debug

#undef byte

// #define DECONVOLVED


void printMemoryUsage() {
    PROCESS_MEMORY_COUNTERS_EX pmc;
    if (GetProcessMemoryInfo(GetCurrentProcess(),
                             reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
                             sizeof(pmc))) {
        std::cout << "RSS (Working Set): "
                  << pmc.WorkingSetSize / (1024.0 * 1024.0) << " MB, "
                  << "Private (Committed): "
                  << pmc.PrivateUsage / (1024.0 * 1024.0) << " MB" << std::endl;
    } else {
        std::cerr << "Failed to get memory info." << std::endl;
    }
}


void ZeroClear(ImageND& input, float threshold);
void BackgroundClear(ImageND& input);
void NormalizeImage(ImageND& input);
void NormalizeImageSum1(ImageND& input);
void ShiftCenter(ImageND& input);
void zaxis_shading_correction(ImageND& images);
float estimate_background(ImageND& input, int n);
void extract_top5percent(ImageND& input, size_t N);


struct StageRec {
    std::string time;
    int id;
    float x;
    float y;
    float z;
};


StageRec GetStageReco(const std::string& filename, int targetID);


int main() {
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    std::string conffile = "C:/Users/LEPP/src/TY_image/app/ImageConf.cfg";
    SimpleConfig conf(conffile);

    // dataset
    std::string inputDir = conf.get("Dataset.InputDirectory", std::string("./"));
    std::string calibrationDir = conf.get("Dataset.CalibrationDirectory", std::string("./"));

    // image info
    int width = conf.get("Image.Width", 1280);
    int height = conf.get("Image.Height", 1024);
    int depth = conf.get("Image.Depth", 800);
    int bitDepth = conf.get("Image.BitDepth", 10);
    int start_view_id = conf.get("Image.StartViewID",0);
    int end_view_id = conf.get("Image.EndViewID",100);

    // area info
    int cw = conf.get("Area.ROIWidth", width);
    int ch = conf.get("Area.ROIHeight", height);
    int cd = conf.get("Area.ROIDepth", depth); // デフォルト値を設定

    // deconvolution
    double epsilon = conf.get("Deconvolution.Epsilon", 0.001);
    double gamma = conf.get("Deconvolution.Gamma", 1.0);
    double signalSpectol = conf.get("Deconvolution.SignalSpectol", 10.0);
    std::string kernelDir = conf.get("Deconvolution.KernelDirectory", std::string("./"));
    std::string noiseDir = conf.get("Deconvolution.NoiseDirectory", std::string("./"));

    // kernel info
    int kw = conf.get("Kernel.Width", 15);
    int kh = conf.get("Kernel.Height", 15);
    int kd = conf.get("Kernel.Depth", 28);

    // clustering
    double clustering_threshold = conf.get("Clustering.Threshold", 0.05);

    // surface detection
    int binsforsurfdetection = conf.get("SurfaceDetection.BinsForSurfaceDetection", 50);
    int surface_clusters_threshold = conf.get("SurfaceDetection.SurfaceClustersThreshold", 100);

    // image to PCL conversion
    float xpitch = conf.get("PCLConversion.XPitch", 0.1f);
    float ypitch = conf.get("PCLConversion.YPitch", 0.1f);
    float zpitch = conf.get("PCLConversion.ZPitch", 0.1f);

    // Microtrack detection
    float top_radius = conf.get("Microtrack.TopRadius", 0.5f);
    float top_height = conf.get("Microtrack.TopHeight", 2.0f);
    int top_min_inliers = conf.get("Microtrack.TopMinInliers", 5);
    float top_voxel_size = conf.get("Microtrack.TopVoxelSize", 0.2f);
    float bottom_radius = conf.get("Microtrack.BottomRadius", 0.3f);
    float bottom_height = conf.get("Microtrack.BottomHeight", 1.5f);
    int bottom_min_inliers = conf.get("Microtrack.BottomMinInliers", 3);
    float bottom_voxel_size = conf.get("Microtrack.BottomVoxelSize", 0.1f);
    float merge_distanse = conf.get("Microtrack.MergeDistance", 0.2f);
    float merge_angle = conf.get("Microtrack.MergeAngle", 15.0f);
    std::string line_algorithm = conf.get("Microtrack.LineAlgorithm", std::string("chain"));
    std::string merge_algorithm = conf.get("Microtrack.MergeAlgorithm", std::string("2Ddistance"));
    std::string fit_algorithm = conf.get("Microtrack.FitAlgorithm", std::string("weighted"));

    // 確認のため、いくつかの値を出力
    std::cout << "Input Directory: " << std::string(inputDir) << std::endl;
    std::cout << "Image Width: " << width << std::endl;
    std::cout << "ROI Width: " << cw << std::endl;
    std::cout << "Start view num: " << start_view_id << std::endl;
    std::cout << "End view num: " << end_view_id << std::endl;



//Algorithm Start***********************************************************************************
//Calibration Imageのロード  ********************************************  
#ifndef DECONVOLVED
    initializeCUDA();
    std::cout << __LINE__ << " "; printMemoryUsage();

    ImageND gain(width,height, 1);
    loadImageAutoFast(calibrationDir + "\\gain.raw", gain, 32, false);
    ImageND offset(width ,height, 1);
    loadImageAutoFast(calibrationDir + "\\offset.raw", offset, 32, false);
    std::cout << __LINE__ << " "; printMemoryUsage();

    int x0 = (width - cw) / 2;
    int y0 = (height - ch) / 2;
    int z0 = (depth - cd) / 2;

    ImageND cropped_gain = crop(gain, x0, y0, 0, cw, ch, 1);
    ImageND cropped_offset = crop(offset, x0, y0, 0, cw, ch, 1);
    std::cout << __LINE__ << " "; printMemoryUsage();

    std::string cropped_gain_path = inputDir + "\\cropped_gain.raw";
    std::string cropped_offset_path = inputDir + "\\cropped_offset.raw";
    saveImageAuto(cropped_gain_path, cropped_gain, 32, false);
    saveImageAuto(cropped_offset_path, cropped_offset, 32, false);
    std::cout << __LINE__ << " "; printMemoryUsage();

//PSFのロード、ゼロクリア、シフト*****************************
    ImageND kernel(kw, kh, kd);
    loadImageAutoFast(kernelDir, kernel, 32, false);
    std::cout << __LINE__ << " "; printMemoryUsage();

    BackgroundClear(kernel);
    std::cout << __LINE__ << " "; printMemoryUsage();
    
    //中央が0,0,0に来るようにシフト
    std::vector<Cluster> clst = Clustering(kernel, 6.0f/255.0f, CLST_DFS);
    if(clst.size() == 0){
        std::cerr << "No cluster found in the kernel image." << std::endl;
        return 0;
    }
    point cog = clst[0].getCOG();
    std::cout << "Kernel COG: (" << cog.x << ", " << cog.y << ", " << cog.z << ")" << std::endl;
        float dx = (kw / 2.0f) - cog.x;
        float dy = (kh / 2.0f) - cog.y;
        float dz = (kd / 2.0f) - cog.z;
        std::cout << "Shifting kernel by (" << dx << ", " << dy << ", " << dz << ")" << std::endl;
        shift(kernel, dx, dy, dz);

    std::cout << __LINE__ << " "; printMemoryUsage();

    //カーネルの総和を１にノーマライズ
    NormalizeImageSum1(kernel);
    std::cout << __LINE__ << " "; printMemoryUsage();

    // カーネルのサイズを画像サイズに合わせる
    int kx0 = (cw - kw) / 2;
    int ky0 = (ch - kh) / 2;
    int kz0 = (cd - kd) / 2;
    // ImageND kernelResized = crop(kernel, -kx0, -ky0, -kz0, cw, ch, cd);
    ImageND kernelResized(cw,ch,cd);
    cropInPlace(kernel, kernelResized, -kx0, -ky0, -kz0);
    float halfcw = cw/2.0, halfch = ch/2.0, halfcd = cd/2.0;
    shift(kernelResized, halfcw, halfch, halfcd);
    std::cout << __LINE__ << " "; printMemoryUsage();

    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;


//Noise Imageのロードと成型*********************************************
    ImageND noiseImage(width, height, depth);
    std::cout << noiseDir << std::endl;
    loadImageAutoFast(noiseDir, noiseImage, 32, true);
    // ImageND croppedNoise = crop(noiseImage, x0, y0, z0, cw, ch, cd);
    ImageND croppedNoise(cw,ch,cd);
    cropInPlace(noiseImage,croppedNoise, x0, y0, z0);
    std::cout << __LINE__ << " "; printMemoryUsage();
    
    invert(croppedNoise);

//コンボリューションマニピュレータにカーネル、ノイズ、パラメータを格納しインスタンスを生成
    CudaConvolutionManipulator convolv(epsilon, signalSpectol, kernelResized, croppedNoise);
    std::cout << __LINE__ << " "; printMemoryUsage();

    Release(kernel);
    Release(kernelResized);
    Release(croppedNoise);
    Release(noiseImage);
    std::cout << __LINE__ << " "; printMemoryUsage();

    CUImageND cutopimg(cw, ch, cd);
    std::cout << __LINE__ << " "; printMemoryUsage();

    CUImageND cubottomimg(cw,ch,cd);
    std::cout << __LINE__ << " "; printMemoryUsage();

    CUImageND curectopimg(cw,ch,cd);
    std::cout << __LINE__ << " "; printMemoryUsage();

    CUImageND curecbottomimg(cw,ch,cd);
    std::cout << __LINE__ << " "; printMemoryUsage();
    
#endif //DECONVOLVED
    for(int n = start_view_id; n <= end_view_id; n++){
        std::cout << "Processing index " << n << std::endl;

        std::cout << __LINE__ << " "; printMemoryUsage();
        std::string inputDir_num = inputDir + "\\" + std::to_string(n);
        #ifndef Debug
        std::string outputDir = inputDir_num + "\\Output";
        std::string outputDir_MT = inputDir + "\\MicroTrack\\" + std::to_string(n) + "\\";

        #else 
        std::string outputDir = inputDir_num + "\\Debug_Output";
        std::string outputDir_MT = inputDir + "\\Debug_MicroTrack\\" + std::to_string(n) + "\\";

        #endif

        makeDirectory(outputDir);
        std::string outputDir_ZSC = outputDir + "\\FFC_ZSC";
        makeDirectory(outputDir_ZSC);
        makeDirectory(outputDir_MT);


#ifndef DECONVOLVED
        Timer timer;
        //Basic preparation**********************************************************************
        // std::string inputDir_num = inputDir + "\\";
        
        // Load image
        double duration_s;
        ImageND original_img(width, height, depth);
        std::cout << __LINE__ << " "; printMemoryUsage();//27003.7 MB

        Timer::Time loadImageStart = timer.GetTime();
        loadImageAutoFast(inputDir_num, original_img, bitDepth, true);
        Timer::Time loadImageEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(loadImageStart, loadImageEnd);
        std::cout << "loadImage took time; " << duration_s << " sec" << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();//30679.3 MB

        // ImageND img = crop(original_img, x0, y0, 0, cw, ch, depth);
        ImageND img(cw,ch,depth);
        cropInPlace(original_img, img, x0,y0,0);
        Release(original_img);
        std::cout << __LINE__ << " "; printMemoryUsage();//30679.4 MB

        //Flat field**********************************************
        std::cout << "Start FFC for dataset " << n << std::endl;
        Timer::Time FFCApplyStart = timer.GetTime();
        //  Parallelize the inner loop
        #pragma omp parallel for
        for(int i = 0;i < img.depth; ++i){
            ImageND slice(img.width, img.height, 1);
            cropInPlace(img, slice, 0, 0, i);
            
            apply_linear_ffc(slice, cropped_gain_path, cropped_offset_path);

            //Need to copy back to the main image. This is also thread safe because each slice is processed by a single thread
            // for(int y = 0; y < ch; ++y){
                // for(int x = 0; x < cw; ++x){
                    int imgsize = img.width*img.height;
                    std::memcpy(img.data+imgsize*i,slice.data,imgsize*sizeof(float));

                    // img.at(x, y, i) = slice.at(x, y, 0);
                // }
            // }
            Release(slice);
        }
        Timer::Time FFCApplyEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(FFCApplyStart, FFCApplyEnd);
        std::cout << "FFCApply took time; " << duration_s << " sec" << std::endl;
        std::cout << "FFC complete, Start Zaxis shading correction" << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();// 30680.1 MB

        Timer::Time ZSCStart = timer.GetTime();
        zaxis_shading_correction(img);
        Timer::Time ZSCEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(ZSCStart, ZSCEnd);
        std::cout << "ZSC took time; " << duration_s << " sec" << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();//30680.1 MB.
        
        Timer::Time ImageSaveStart = timer.GetTime();
        std::cout << "Complete. data saving..." << std::endl;
        if(n % 100 == 0){
            makeDirectory(outputDir_ZSC);
            saveImageAuto(outputDir_ZSC, img, 32, false);
        }
        Timer::Time ImageSaveEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(ImageSaveStart, ImageSaveEnd);
        std::cout << "ImageSave took time; " << duration_s << " sec" << std::endl;
        std::cout << "Finish Basic preparation" << n << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();// 30680.1 MB


        //Deconvolution**********************************************************************
        std::cout << "Start Deconvoluton" << std::endl;

        invert(img);
        std::cout << __LINE__ << " "; printMemoryUsage();//30680.1 MB

        // ImageND topImage    = crop(img, 0, 0, 0, img.width, img.height, img.depth / 2);
        // ImageND bottomImage = crop(img, 0, 0, img.depth / 2, img.width, img.height, img.depth / 2);

        ImageND topImage(img.width, img.height, img.depth / 2);
        ImageND bottomImage(img.width, img.height, img.depth / 2);
        cropInPlace(img, topImage, 0,0,0);
        cropInPlace(img, bottomImage, 0,0, img.depth/2);
        Release(img);
        std::cout << __LINE__ << " "; printMemoryUsage();//30680.1 MB

        //分割した画像をそれぞれ既定のサイズまで拡張*
        

        // Release(topImage);
        // Release(bottomImage);
        std::cout << "Input image size: " << topImage.width << "x" << topImage.height << "x" << topImage.depth << std::endl;
        std::cout << "device image: " << cutopimg.getW() << "x" << cutopimg.getH() << "x" << cutopimg.getD() << std::endl;
        cutopimg.copyToDevice(&topImage);
        cubottomimg.copyToDevice(&bottomImage);
        std::cout << __LINE__ << " "; printMemoryUsage();//30680.1 MB

        ImageND toprecon(topImage.width, topImage.height, topImage.depth);
        ImageND bottomrecon(bottomImage.width, bottomImage.height, bottomImage.depth);
        std::cout << __LINE__ << " "; printMemoryUsage();//34687.8 MB

        std::cout << "[Deconv] deconvolution start" << std::endl;
        Timer::Time DeconvStart = timer.GetTime();
        convolv.Deconvolution(cutopimg, curectopimg);
        convolv.Deconvolution(cubottomimg, curecbottomimg);
        Timer::Time DeconvEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(DeconvStart, DeconvEnd);
        std::cout << "[Deconv] Deconvolution took time: " << duration_s << std::endl;
        
        std::cout << "Deconvolution completed" << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();//34688 MB
        
        curectopimg.copyToHost(&toprecon);
        curecbottomimg.copyToHost(&bottomrecon);
        //後処理
        //0~1に正規化
        NormalizeImage(toprecon);
        NormalizeImage(bottomrecon);
        std::cout << "Normalize finished" << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();

        //0.1以下の値をゼロクリア
        ZeroClear(toprecon, 0.1f);
        ZeroClear(bottomrecon, 0.1f);
        
        std::cout << "Zero Clear finished" << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();
        
        flipInX(toprecon);
        flipInX(bottomrecon);
        std::cout << "Flip" << std::endl;
        //弱いメディアンフィルタ
        // medianFilter(toprecon, 3);
        // medianFilter(bottomrecon, 3);

        // ImageND expandedbottomrecon = crop(bottomrecon, 0, 0, z0, cw, ch, depth/2);
        std::cout << __LINE__ << " "; printMemoryUsage();

        if(n % 100 == 0){
            std::string outputDir_psf = outputDir + "\\psf\\";
            makeDirectory(outputDir_psf);
            saveImageAuto(outputDir_psf , kernelResized, 32, true);

            std::string outputDir_deconv = outputDir + "\\deconv\\";
            makeDirectory(outputDir_deconv + "top\\" );
            saveImageAuto(outputDir_deconv + "top\\" , toprecon, 32, true);
            makeDirectory(outputDir_deconv + "bottom\\" );
            saveImageAuto(outputDir_deconv + "bottom\\" , bottomrecon, 32, true);

            std::string outputDir_cropped = outputDir + "\\cropped\\";
            makeDirectory(outputDir_cropped + "top\\");
            saveImageAuto(outputDir_cropped + "top\\", topImage, 32, true);
            makeDirectory(outputDir_cropped + "bottom\\");
            saveImageAuto(outputDir_cropped + "bottom\\", bottomImage, 32, true);

            
        }
        
        Release(topImage);
        Release(bottomImage);
        
        std::cout << __LINE__ << " "; printMemoryUsage();//30680.1 MB

        std::vector<Cluster> topclusters = Clustering(toprecon, clustering_threshold, CLST_DFS);
        std::vector<Cluster> bottomclusters = Clustering(bottomrecon, clustering_threshold, CLST_DFS);
        
        Release(toprecon);
        Release(bottomrecon);
        std::cout << __LINE__ << " "; printMemoryUsage();//26715.4 MB

        // makeDirectory(outputDir);
        makeDirectory(outputDir + "\\cluster");
        SaveClusters(topclusters, outputDir + "\\cluster\\top_clusters.clst");
        SaveClusters(bottomclusters, outputDir + "\\cluster\\bottom_clusters.clst");
        std::cout << __LINE__ << " "; printMemoryUsage();//26717 MB

        // std::cout << topclusters.size() << std::endl;
        // std::cout << bottomclusters.size() << std::endl;
#endif //DECONVOLVED

#ifdef DECONVOLVED
        std::string clstinputDir = inputDir_num + "\\Output\\cluster";
        std::vector< Cluster> topclusters = LoadClusters(clstinputDir + "\\top_clusters.clst");
        std::vector< Cluster> bottomclusters = LoadClusters(clstinputDir + "\\bottom_clusters.clst");
        std::cout << __LINE__ << " "; printMemoryUsage();

#endif
        std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

        std::cout << "Translating clusters..." << std::endl;
        int offset = depth / 2.0;
        StageRec record = GetStageReco(inputDir+std::string("\\StageLog.csv"), n);
        float xoffset = record.x;
        float yoffset = record.y;
        std::cout << "stage position::" << xoffset << " : " << yoffset << std::endl;
        int xoffsetpix = static_cast<int>(xoffset / xpitch);
        int yoffsetpix = static_cast<int>(yoffset / ypitch);
        std::cout << "pixel offset : " << xoffsetpix << " : " << yoffsetpix << std::endl;
        for (auto& cluster : bottomclusters) {
            cluster.translate(xoffsetpix, yoffsetpix, offset);
        }
        for(auto& cluster: topclusters){
            cluster.translate(xoffsetpix, yoffsetpix, 0);
        }
        std::cout << __LINE__ << " "; printMemoryUsage();


        std::cout << "Detecting surfaces..." << std::endl;
        
        std::filesystem::path topSurfacePngPath = std::filesystem::path(outputDir_MT) / "top_surface.png";
        std::filesystem::path topSurfaceRootPath = std::filesystem::path(outputDir_MT) / "top_surface.root";
        std::filesystem::path bottomSurfacePngPath = std::filesystem::path(outputDir_MT) / "bottom_surface.png";
        std::filesystem::path bottomSurfaceRootPath = std::filesystem::path(outputDir_MT) / "bottom_surface.root";
        std::cout << __LINE__ << " "; printMemoryUsage();

        auto topsurfaces = SurfaceDetection(topclusters, depth, zpitch, binsforsurfdetection, surface_clusters_threshold,
            topSurfacePngPath.string(), topSurfaceRootPath.string(), SurfaceDetection_ClusterDistribution);
        auto bottomSurfaces = SurfaceDetection(bottomclusters, depth, zpitch, binsforsurfdetection, surface_clusters_threshold,
            bottomSurfacePngPath.string(), bottomSurfaceRootPath.string(), SurfaceDetection_ClusterDistribution);

        std::cout << "Top surfaces: " << topsurfaces.first << ", " << topsurfaces.second << std::endl;
        std::cout << "Bottom surfaces: " << bottomSurfaces.first << ", " << bottomSurfaces.second << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();

        std::string surfaceFilepath = outputDir_MT + "\\surfaces.txt";
        std::ofstream surfaceFile(surfaceFilepath);
        if (surfaceFile.is_open()) {
            surfaceFile << "# Surface detection results (unit: um)\n";
            surfaceFile << "TopSurfaceMin: " << topsurfaces.first << "\n";
            surfaceFile << "TopSurfaceMax: " << topsurfaces.second << "\n";
            surfaceFile << "BottomSurfaceMin: " << bottomSurfaces.first << "\n";
            surfaceFile << "BottomSurfaceMax: " << bottomSurfaces.second << "\n";
            surfaceFile << "TopLayerThickness: " << (topsurfaces.second - topsurfaces.first) << "\n";
            surfaceFile << "BottomLayerThickness: " << (bottomSurfaces.second - bottomSurfaces.first) << "\n";
            surfaceFile.close();
            std::cout << "[INFO] Surface data saved to surfaces.txt" << std::endl;
        } else {
            std::cerr << "[ERROR] Could not write surfaces.txt" << std::endl;
        }
        std::cout << __LINE__ << " "; printMemoryUsage();

        //クラスターを点群にコンバート
        std::cout << "Converting clusters to point clouds..." << std::endl;
        ClusterToPointCloud converter(xpitch, ypitch, zpitch, 2, 2, 5);
        PointCloud topPointCloud = converter.convertToPointCloudByZSliceCentroid(topclusters);
        PointCloud bottomPointCloud = converter.convertToPointCloudByZSliceCentroid(bottomclusters);

        PointCloud topPointCloud_3D = converter.convertToPointCloudByCentroid(topclusters);
        PointCloud bottomPointCloud_3D = converter.convertToPointCloudByCentroid(bottomclusters);

        std::cout << __LINE__ << " "; printMemoryUsage();
        
        std::cout << "Top point cloud size: " << topPointCloud.getSize() << std::endl;
        std::cout << "Top candidate point cloud size: " << topPointCloud_3D.getSize() << std::endl;
        
        std::cout << "Bottom point cloud size: " << bottomPointCloud.getSize() << std::endl;
        std::cout << "Bottom candidate point cloud size: " << bottomPointCloud_3D.getSize() << std::endl;
        

        std::cout << __LINE__ << " "; printMemoryUsage();

        //マイクロトラック検出
        std::cout << "Detecting MicroTracks..." << std::endl;
        LineCandidateCut cutfunc = [](const point& p1, const point& p2) {
            float dist = calcDistance(p1, p2);
            if (dist > 100.0f || dist < 3.0f) return false;
            float dx = p2.x - p1.x, dy = p2.y - p1.y, dz = p2.z - p1.z;
            if (dz == 0) return false;
            float tanX = dx / dz, tanY = dy / dz;
            return sqrt(tanX * tanX + tanY * tanY) < 0.2f;
        };
        std::cout << __LINE__ << " "; printMemoryUsage();

        
        //マイクロトラックビルダーの作成

        MicroTrackBuilder topBuilder(top_radius, top_height, top_min_inliers, top_voxel_size, TopLayer, cutfunc);
        // std::vector<MicroTrack> topTracks = topBuilder.build(topPointCloud, line_algorithm, fit_algorithm);
        std::vector<MicroTrack> topTracks = topBuilder.build_candidateLinedetection(topPointCloud, topPointCloud_3D);
        float topCenterZ = (topsurfaces.first + topsurfaces.second) / 2.0f;

        MicroTrackBuilder bottomBuilder(bottom_radius, bottom_height, bottom_min_inliers, bottom_voxel_size, BottomLayer, cutfunc);
        // std::vector<MicroTrack> bottomTracks = bottomBuilder.build(bottomPointCloud, line_algorithm, fit_algorithm);
        std::vector<MicroTrack> bottomTracks = bottomBuilder.build_candidateLinedetection(bottomPointCloud, bottomPointCloud_3D);
        float bottomCenterZ = (bottomSurfaces.first + bottomSurfaces.second) / 2.0f;


        //検出したマイクロトラックを合成
        merge(merge_algorithm, topTracks, topCenterZ, merge_distanse, merge_angle);

        merge(merge_algorithm, bottomTracks, bottomCenterZ, merge_distanse, merge_angle);

        std::cout << "Top tracks size: " << topTracks.size() << std::endl;
        std::cout << "Bottom tracks size: " << bottomTracks.size() << std::endl;
        std::cout << __LINE__ << " "; printMemoryUsage();

        //トラックごとに輝度値の極大値となるような点のみを保持していく
        for(auto& mt : topTracks){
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
        std::cout << __LINE__ << " "; printMemoryUsage();

        for(auto& mt : bottomTracks){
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
        std::cout << __LINE__ << " "; printMemoryUsage();
        
        //マイクロトラックのリフィット
        std::cout << "Refitting MicroTracks..." << std::endl;
        // float factor = 0.01f; // 重みの係数
        // Refit_weighted(topTracks, factor, topsurfaces.second);
        // Refit_weighted(bottomTracks, factor, bottomSurfaces.first);
        JustRefit(topTracks);
        JustRefit(bottomTracks);
        std::cout << "Refitting complete" << std::endl;
        //マイクロトラックの保存
        std::filesystem::path topTrackFilename = std::filesystem::path(outputDir_MT) / "topMT.root";
        std::filesystem::path bottomTrackFilename = std::filesystem::path(outputDir_MT) / "bottomMT.root";

        saveMicroTracks(topTracks, topTrackFilename.string(), xoffset, yoffset);
        saveMicroTracks(bottomTracks, bottomTrackFilename.string(), xoffset, yoffset);
        std::cout << __LINE__ << " "; printMemoryUsage();

    }
    return 0;
}

float estimate_background(ImageND& input, int nslice) {
    const size_t N = static_cast<size_t>(input.width) * input.height;
    std::vector<float> data(N);

    for (int i = 0; i < input.height; i++) {
        for (int j = 0; j < input.width; j++) {
            int index = j + i * input.width;
            data[index] = input.at(j, i, nslice);
        }
    }

    size_t k = static_cast<size_t>(N * 0.05); // 上位5%
    if (k == 0) k = 1;

    std::nth_element(data.begin(), data.begin() + k, data.end(), std::greater<float>());
    float sum = std::accumulate(data.begin(), data.begin() + k, 0.0f);

    return sum / k;
}


void zaxis_shading_correction(ImageND& images) {
    Timer timer;
    const size_t N = static_cast<size_t>(images.width) * images.height;
    const int nimages = images.depth;

    std::vector<float> backgrounds(nimages);
    backgrounds.reserve(nimages);

    Timer::Time start = timer.GetTime();
   
    #pragma omp parallel for
    for (int i = 0; i < nimages; i++) {
        float bg = estimate_background(images, i);
        backgrounds[i] = bg;
    }

    Timer::Time end = timer.GetTime();
    double duration_s = Timer::GetDurationSeconds(start, end);
    std::cout << "Background estimation took " << duration_s << " sec" << std::endl;

    // 全体の基準値
    float global_bg = std::accumulate(backgrounds.begin(), backgrounds.end(), 0.0f) 
                      / backgrounds.size();

    // 補正（スケーリング方式）
    start = timer.GetTime();

    #pragma omp parallel for
    for (int i = 0; i < nimages; i++) {
        float scale = global_bg / backgrounds[i];
        float* slice_ptr = images.data + static_cast<size_t>(i) * N;
        for (size_t j = 0; j < N; j++) {
            slice_ptr[j] *= scale;
        }
    }

    end = timer.GetTime();
    duration_s = Timer::GetDurationSeconds(start, end);
    std::cout << "Calibration took " << duration_s << " sec" << std::endl;
}


void NormalizeImage(ImageND& input){
    //0~1に正規化
    float maxVal = 0.0f;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if(input.at(x, y, z) > maxVal) {
                    maxVal = input.at(x, y, z);
                }
            }
        }
    }
    std::cout << "Max value: " << maxVal << std::endl;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                input.at(x, y, z) /= maxVal;
            }
        }
    }
}


void NormalizeImageSum1(ImageND& input){
    double sum = 0.0f;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                sum += input.at(x, y, z);
            }
        }
    }
    std::cout << "Sum: " << sum << std::endl;
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                input.at(x, y, z) /= static_cast<float>(sum);
            }
        }
    }
}
void ZeroClear(ImageND& input, float threshold){
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if(input.at(x, y, z) < threshold) {
                    input.at(x, y, z) = 0.0f;
                }
            }
        }
    }
}

void BackgroundClear(ImageND& input) {
    std::vector<float> rim;
    rim.reserve((input.width * input.height +
                 input.height * input.depth +
                 input.width * input.depth) * 2);

    // 外周画素を収集
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                if (x == 0 || x == input.width-1 ||
                    y == 0 || y == input.height-1 ||
                    z == 0 || z == input.depth-1) {
                    rim.push_back(input.at(x, y, z));
                }
            }
        }
    }

    if (rim.empty()) return;

    // 背景を中央値で推定
    std::nth_element(rim.begin(), rim.begin() + rim.size()/2, rim.end());
    double background = rim[rim.size()/2];
    std::cout << "Estimated background: " << background << std::endl;

    // 背景を引いて、負値は0にクリップ
    for(int z = 0; z < input.depth; ++z){
        for(int y = 0; y < input.height; ++y){
            for(int x = 0; x < input.width; ++x){
                float v = input.at(x, y, z) - (float)background;
                if (v < 0.0f) v = 0.0f;
                input.at(x, y, z) = v;
            }
        }
    }
}


StageRec GetStageReco(const std::string& filename, int targetID) {
    std::ifstream file(filename);
    StageRec record;

    if (!file.is_open()) {
        std::cerr << "Error: failed to open " << filename << std::endl;
        return record;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        if (line.empty()) continue;

        // 最初の2行（ヘッダ行）はスキップ
        if (lineNum <= 2) continue;

        std::stringstream ss(line);
        std::string timeStr, idStr, xStr, yStr, zStr;

        // CSVをカンマで分割
        if (!std::getline(ss, timeStr, ',')) continue;
        if (!std::getline(ss, idStr, ',')) continue;
        if (!std::getline(ss, xStr, ',')) continue;
        if (!std::getline(ss, yStr, ',')) continue;
        if (!std::getline(ss, zStr, ',')) continue;

        int id = std::stoi(idStr);
        if (id == targetID) {
            
            record.time = timeStr;
            record.id = id;
            record.x = std::stod(xStr);
            record.y = std::stod(yStr);
            record.z = std::stod(zStr);
            return record;  // 見つかったら即return
        }
    }

    // 見つからなかった場合
    return record;
}