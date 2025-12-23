cmake_minimum_required(VERSION 3.12)
project(ImageLib VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)
# Find OpenMP
find_package(OpenMP REQUIRED)
if (OpenMP_FOUND)
    message(STATUS "OpenMP found.")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")  # Add OpenMP flags
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_CXX_LIBRARIES}") # Add OpenMP libraries
    add_definitions(-DUSE_OPENMP) # Define preprocessor macro
else()
    message(WARNING "OpenMP not found.  Building without OpenMP support.")
endif()


# 環境変数 ROOTSYS の値を取得
if (DEFINED ENV{ROOTSYS})
    set(ROOT_DIR $ENV{ROOTSYS})
    message(STATUS "Found ROOTSYS environment variable: ${ROOT_DIR}")

    # コンパイラオプション
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /I${ROOT_DIR}/include /std:c++17 /Zc:__cplusplus /EHsc /MD")

    # リンクするライブラリ
    set(ROOT_LIBS
        libCore.lib
        libHist.lib
        libTree.lib
        libRIO.lib
        libGpad.lib
        libGraf.lib
        libPhysics.lib
    )

    # リンカオプション
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /LIBPATH:${ROOT_DIR}/lib")

    # ROOTSYS を定義
    add_definitions(-DROOTSYS)
else()
    message(STATUS "ROOTSYS environment variable not defined. Building without ROOT support.")
endif()


# CUDA Toolkit を検索 (cuFFT と CUDA を明示的に要求)
find_package(CUDA REQUIRED COMPONENTS cudart cufft)
message(STATUS "CUDA Toolkit found: ${CUDA_TOOLKIT_ROOT_DIR}")
message(STATUS "CUDA_LIBRARIES: ${CUDA_LIBRARIES}")
message(STATUS "CUDA_cuFFT_LIBRARY: ${CUDA_cufft_LIBRARY}")
message(STATUS "CUDA_CUDA_LIBRARY: ${CUDA_CUDA_LIBRARY}")
set(CUDA_NVCC_FLAGS "${CUDA_NVCC_FLAGS} -allow-unsupported-compiler -std=c++17")
message(STATUS "CUDA_NVCC_FLAGS: ${CUDA_NVCC_FLAGS}")

include_directories(
    ${CMAKE_SOURCE_DIR}/../../include
    ${CUDA_INCLUDE_DIRS}
)


# ヘッダファイルの場所
include_directories(
    ${CMAKE_SOURCE_DIR}/../include
)

# ImageLib のソースファイル
set(IMAGELIB_SOURCES
    ../src/ImageND.cpp
    ../src/Filter.cpp
    ../src/RawIO.cpp
    ../src/FlatField.cpp
    ../src/BasicProcessing.cpp
)

# ClusterLib のソースファイル
set(CLUSTERLIB_SOURCES
    ../src/Cluster.cpp
    ../src/ClusterToPointCloud.cpp
)

set(TRACKLIB_SOURCES
    ../src/Track.cpp
)

set(PCLLIB_SOURCES
    ../src/PointCloud.cpp
)

set(MICROTRACK_SOURCES
    ../src/MicroTrack.cpp
)

set(BASETRACK_SOURCES
    ../src/BaseTrack.cpp
)

set(ALGORITHM_SOURCES
    ../src/AlgorithmList.cpp
)

set(LINEDETECTION_SOURCES
    ../src/LineDetection.cpp
)

set(NR3_SOURCES
    ../src/NR3/fourier.cpp
    ../src/NR3/NRMatrix.cpp
    ../src/NR3/convolution.cpp
    ../src/NR3/fourier_ndim.cpp
)

set(FFT_SOURCES
    ../src/FFT/CuFFTWrapper.cpp
)

set(CUDAIMAGELIB_SOURCES
    ../src/CUImageND.cpp
)

set(CUDA_KERNELS_SOURCES
    ../src/CUDA/CUImageKernel.cu
    ../src/FFT/CUDAConvKernel.cu
    ../src/FFT/CUDAPOCKernel.cu
)

set(CONVOLUTION_SOURCES
    ../src/FFT/CUDAConvolutionManipulator.cpp
)

set(POC_SOURCES
    ../src/FFT/CudaPhaseOnlyCorrection.cpp
)


add_library(AlgorithmListLib STATIC ${ALGORITHM_SOURCES})
add_library(LineDetectionLib STATIC ${LINEDETECTION_SOURCES})

# ライブラリ作成
add_library(ImageLib STATIC ${IMAGELIB_SOURCES})
add_library(ClusterLib STATIC ${CLUSTERLIB_SOURCES})
add_library(TrackLib STATIC ${TRACKLIB_SOURCES})
add_library(PCLLib STATIC ${PCLLIB_SOURCES})
add_library(MicroTrackLib STATIC ${MICROTRACK_SOURCES})
add_library(BaseTrackLib STATIC ${BASETRACK_SOURCES})
add_library(NR3Lib STATIC ${NR3_SOURCES})
CUDA_ADD_LIBRARY(CUDAKernelLib STATIC ${CUDA_KERNELS_SOURCES})
add_library(CUDAImageLib STATIC ${CUDAIMAGELIB_SOURCES})
add_library(FFTLib STATIC ${FFT_SOURCES})
add_library(ConvolutionLib STATIC ${CONVOLUTION_SOURCES})
add_library(POCLib STATIC ${POC_SOURCES})

# テスト実行ファイルを作成
# add_executable(Tracking_MT ../Tracking_MT.cpp)
# add_executable(ClusterToMicroTrack ../ClusterToMicroTrack.cpp)
# add_executable(ImageToCluster ../ImageToCluster.cpp)
# add_executable(MicroTrackToBaseTrack ../MicroTrackToBaseTrack.cpp)
# add_executable(BT_merge ../BT_merge.cpp)
add_executable(BT_merge_robast ../BT_merge_robast.cpp)
# add_executable(BTRanking ../BTRanking.cpp)
# add_executable(Deconvolution ../Deconvolution.cpp)
# add_executable(MagnitudeAnalysis ../MagnitudeAnalysis.cpp)
# add_executable(CalcurateFFCParam ../CalcurateFFCParam.cpp)
# add_executable(Basic_Preparation ../Basic_Preparation.cpp)
# add_executable(ImageToClusterDeconvolved ../ImageToClusterDeconvolved.cpp)
# add_executable(AnalizeCluster ../Analizecluster.cpp)
add_executable(CreatePSF ../CreatePSF.cpp)
add_executable(PSF_average ../PSF_average.cpp)
add_executable(ImageToBT ../ImageToBT.cpp)
add_executable(Aberration_Check ../Aberration_Check.cpp)
# add_executable(Refitting ../Refitting.cpp)

# すべての実行ファイルにライブラリをリンク
# set(EXECUTABLES CreatePSF ImageToBT AnalizeCluster ClusterToMicroTrack ImageToCluster MicroTrackToBaseTrack BT_merge BT_merge_robast Deconvolution MagnitudeAnalysis CalcurateFFCParam Basic_Preparation ImageToClusterDeconvolved)

set(EXECUTABLES CreatePSF PSF_average ImageToBT BT_merge_robast Aberration_Check)
foreach(TARGET ${EXECUTABLES})
    target_link_libraries(${TARGET} 
        ImageLib
        ClusterLib
        TrackLib
        PCLLib
        MicroTrackLib
        BaseTrackLib
        AlgorithmListLib
        LineDetectionLib
        NR3Lib
        CUDAImageLib
        CUDAKernelLib
        ${CUDA_LIBRARIES}
        ${CUDA_cufft_LIBRARY}  # cuFFT ライブラリ
        ${CUDA_CUDA_LIBRARY}  # CUDA ライブラリ
        ConvolutionLib
        FFTLib
        POCLib
        ${ROOT_LIBS}
    )
    if (OpenMP_FOUND)
        target_link_libraries(${TARGET} OpenMP::OpenMP_CXX)
    endif()

    # テスト実行ファイルにヘッダーファイルの場所を伝える
    target_include_directories(${TARGET} 
        PRIVATE
        ${CMAKE_SOURCE_DIR}/../include
        ${CMAKE_CURRENT_SOURCE_DIR}
    )
endforeach()