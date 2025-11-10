#include "cxxopts.hpp"
#include "utility.h"
#include "SimpleConfig.h"
#include "function.h"

#include "Image/ImageND.h"
#include "Image/Filter.h"
#include "Image/RawIO.h"
#include "Image/Crop.h"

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

void ZeroClear(ImageND& input, float threshold);
void BackgroundClear(ImageND& input);
void NormalizeImage(ImageND& input);
void NormalizeImageSum1(ImageND& input);
void ShiftCenter(ImageND& input);
void zaxis_shading_correction(ImageND& images);
float estimate_background(ImageND& input, int n);
void extract_top5percent(ImageND& input, size_t N);
void Release(ImageND& img){
    delete[] img.data;
    img.data = nullptr;
    img.width = 0;
    img.height = 0;
    img.depth = 0;
}

int main() {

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
    std::cout << "Clustering Threshold: " << clustering_threshold << std::endl;
    std::cout << "Line Algorithm: " << line_algorithm << std::endl;
    std::cout << "Start view num: " << start_view_id << std::endl;
    std::cout << "End view num: " << end_view_id << std::endl;



//Calibration Imageのロード    
    ImageND gain(width,height, 1);
    loadImageAuto(calibrationDir + "\\gain.raw", gain, 32, false);
    ImageND offset(width ,height, 1);
    loadImageAuto(calibrationDir + "\\offset.raw", offset, 32, false);

    int x0 = (width - cw) / 2;
    int y0 = (height - ch) / 2;
    int z0 = (depth - cd) / 2;

    ImageND cropped_gain = crop(gain, x0, y0, 0, cw, ch, 1);
    ImageND cropped_offset = crop(offset, x0, y0, 0, cw, ch, 1);

    std::string cropped_gain_path = inputDir + "\\cropped_gain.raw";
    std::string cropped_offset_path = inputDir + "\\cropped_offset.raw";
    saveImageAuto(cropped_gain_path, cropped_gain, 32, false);
    saveImageAuto(cropped_offset_path, cropped_offset, 32, false);
//PSFのロード、ゼロクリア、シフト*****************************
    ImageND kernel(kw, kh, kd);
    std::cout << kernelDir << std::endl;
    loadImageAuto(kernelDir, kernel, 32, false);

    BackgroundClear(kernel);

    // カーネルのサイズを画像サイズに合わせる
    int kx0 = (cw - kw) / 2;
    int ky0 = (ch - kh) / 2;
    int kz0 = (cd - kd) / 2;
    ImageND kernelResized= crop(kernel, 0,0,0, cw, ch, cd);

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


    //カーネルの総和を１にノーマライズ
    NormalizeImageSum1(kernel);

    std::cout << "Kernel size: " << kernelResized.width << "x" << kernelResized.height << "x" << kernelResized.depth << std::endl;

    ImageND noiseImage(width, height, depth);
    std::cout << noiseDir << std::endl;
    loadImageAuto(noiseDir, noiseImage, 32, true);
    ImageND croppedNoise = crop(noiseImage, x0, y0, z0, cw, ch, cd);
    invert(croppedNoise);

    for(int n = start_view_id; n <= end_view_id; n++){
        Timer timer;
        //Basic preparation**********************************************************************
        std::string inputDir_num = inputDir + "\\" + std::to_string(n);
        // std::string inputDir_num = inputDir + "\\";
        std::string outputDir = inputDir_num + "\\Output";
        std::string outputDir_ZSC = outputDir + "\\FFC_ZSC";
        makeDirectory(outputDir);
        makeDirectory(outputDir_ZSC);
        // Load image
        double duration_s;
        ImageND original_img(width, height, depth);

        Timer::Time loadImageStart = timer.GetTime();
        loadImageAuto(inputDir_num, original_img, bitDepth, true);
        Timer::Time loadImageEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(loadImageStart, loadImageEnd);
        std::cout << "loadImage took time; " << duration_s << " sec" << std::endl;

        ImageND img = crop(original_img, x0, y0, 0, cw, ch, cd);
        Release(original_img);
        std::cout << "Start FFT for dataset " << n << std::endl;
        Timer::Time FFCApplyStart = timer.GetTime();
        //  Parallelize the inner loop
        #pragma omp parallel for
        for(int i = 0;i < img.depth; ++i){
            ImageND slice = img.crop(0, 0, i, img.width, img.height, 1);
            
            apply_linear_ffc(slice, cropped_gain_path, cropped_offset_path);

            //Need to copy back to the main image. This is also thread safe because each slice is processed by a single thread
            for(int y = 0; y < ch; ++y){
                for(int x = 0; x < cw; ++x){
                    img.at(x, y, i) = slice.at(x, y, 0);
                }
            }
        }
        Timer::Time FFCApplyEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(FFCApplyStart, FFCApplyEnd);
        std::cout << "FFCApply took time; " << duration_s << " sec" << std::endl;
        std::cout << "FFC complete, Start Zaxis shading correction" << std::endl;

        Timer::Time ZSCStart = timer.GetTime();
        zaxis_shading_correction(img);
        Timer::Time ZSCEnd = timer.GetTime();
        duration_s = Timer::GetDurationSeconds(ZSCStart, ZSCEnd);
        std::cout << "ZSC took time; " << duration_s << " sec" << std::endl;
        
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


//Deconvolution**********************************************************************
        std::cout << "Start Deconvoluton" << std::endl;
        ImageND kernel_copy = kernelResized; // コピーを作成
        ImageND noise_copy = croppedNoise;
        std::cout << "Processing index " << n << std::endl;

        invert(img);

        ImageND topImage    = crop(img, 0, 0, 0, width, height, depth / 2);
        ImageND bottomImage = crop(img, 0, 0, depth / 2, width, height, depth / 2);
        Release(img);
        //分割した画像をそれぞれ既定のサイズまで拡張**********************************************
        

        ImageND expandedTop = crop(topImage, -x0, -y0, -z0, cw, ch, cd);
        ImageND expandedBottom = crop(bottomImage, -x0, -y0, -z0, cw, ch, cd);
        Release(topImage);
        Release(bottomImage);
        std::cout << "Input image size: " << expandedTop.width << "x" << expandedTop.height << "x" << expandedTop.depth << std::endl;

        // ImageND toprecon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedTop, kernelResized, epsilon, croppedNoise, signalSpectol);
        // ImageND toprecon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedTop, m3FFTKernel, epsilon, m3FFTNoise, signalSpectol);
        // ImageND bottomrecon = NRMatrix::deconvolve3D_Winner_NoiseImage(expandedBottom, m3FFTKernel, epsilon, m3FFTNoise, signalSpectol);
        ImageND toprecon = NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(expandedTop, kernel_copy, epsilon, noise_copy, signalSpectol);
        ImageND bottomrecon = NRMatrix::deconvolve3D_Winner_NoiseImage_pocketfft(expandedBottom, kernel_copy, epsilon, noise_copy, signalSpectol);

        std::cout << "Deconvolution completed" << std::endl;

        //後処理
        //0~1に正規化
        NormalizeImage(toprecon);
        NormalizeImage(bottomrecon);
        std::cout << "Normalize finished" << std::endl;

        //0.1以下の値をゼロクリア
        ZeroClear(toprecon, 0.1f);
        ZeroClear(bottomrecon, 0.1f);
        
        std::cout << "Zero Clear finished" << std::endl;
        
        //弱いメディアンフィルタ
        medianFilter(toprecon, 3);
        medianFilter(bottomrecon, 3);

        std::cout << "padding" << std::endl;
        ImageND expandedtoprecon = crop(toprecon,0,0,z0,cw, ch, depth/2);
        ImageND expandedbottomrecon = crop(bottomrecon, 0, 0, z0, cw, ch, depth/2);

        if(n % 100 == 0){
            std::string outputDir_deconv = outputDir + "\\deconv\\";
            makeDirectory(outputDir_deconv + "top\\" );
            saveImageAuto(outputDir_deconv + "top\\" , expandedtoprecon, 32, true);
            makeDirectory(outputDir_deconv + "bottom\\" );
            saveImageAuto(outputDir_deconv + "bottom\\" , expandedbottomrecon, 32, true);
        }
        
        Release(expandedtoprecon);
        Release(expandedbottomrecon);
        Release(toprecon);
        Release(bottomrecon);

        std::vector<Cluster> topclusters = Clustering(toprecon, clustering_threshold, CLST_DFS);
        std::vector<Cluster> bottomclusters = Clustering(bottomrecon, clustering_threshold, CLST_DFS);
        makeDirectory(outputDir);
        makeDirectory(outputDir + "\\cluster");
        SaveClusters(topclusters, outputDir + "\\cluster\\top_clusters.clst");
        SaveClusters(bottomclusters, outputDir + "\\cluster\\bottom_clusters.clst");

        std::cout << topclusters.size() << std::endl;
        std::cout << bottomclusters.size() << std::endl;

        
        std::cout << "Clusters found: " << topclusters.size() << ", " << bottomclusters.size() << std::endl;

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

    std::vector<float> backgrounds;
    backgrounds.reserve(nimages);

    Timer::Time start = timer.GetTime();

    for (int i = 0; i < nimages; i++) {
        float bg = estimate_background(images, i);
        backgrounds.push_back(bg);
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