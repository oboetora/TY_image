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




# ヘッダファイルの場所
include_directories(
    ${CMAKE_SOURCE_DIR}/../../include
)

# ImageLib のソースファイル
set(IMAGELIB_SOURCES
    ../../src/ImageND.cpp
    ../../src/Filter.cpp
    ../../src/RawIO.cpp
    ../../src/FlatField.cpp
)

# ClusterLib のソースファイル
set(CLUSTERLIB_SOURCES
    ../../src/Cluster.cpp
    ../../src/ClusterToPointCloud.cpp
)

set(TRACKLIB_SOURCES
    ../../src/Track.cpp
)

set(PCLLIB_SOURCES
    ../../src/PointCloud.cpp
)

set(MICROTRACK_SOURCES
    ../../src/MicroTrack.cpp
)

set(BASETRACK_SOURCES
    ../../src/BaseTrack.cpp
)

set(ALGORITHM_SOURCES
    ../../src/AlgorithmList.cpp
)

set(LINEDETECTION_SOURCES
    ../../src/LineDetection.cpp
)

set(NR3_SOURCES
    ../../src/NR3/fourier.cpp
    ../../src/NR3/NRMatrix.cpp
    ../../src/NR3/convolution.cpp
    ../../src/NR3/fourier_ndim.cpp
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

# テスト実行ファイルを作成
add_executable(mtbttest ../test/mtbttest.cpp)
# add_executable(Tracking_MT ../Tracking_MT.cpp)
# add_executable(ClusterToMicroTrack ../ClusterToMicroTrack.cpp)
# add_executable(ImageToCluster ../ImageToCluster.cpp)
# add_executable(MicroTrackToBaseTrack ../MicroTrackToBaseTrack.cpp)
# add_executable(BT_merge ../BT_merge.cpp)
# add_executable(BT_merge_robast ../BT_merge_robast.cpp)
# add_executable(BTRanking ../BTRanking.cpp)
# add_executable(Deconvolution ../Deconvolution.cpp)
# add_executable(MagnitudeAnalysis ../MagnitudeAnalysis.cpp)
# add_executable(CalcurateFFCParam ../CalcurateFFCParam.cpp)
# add_executable(Basic_Preparation ../Basic_Preparation.cpp)
# add_executable(ImageToClusterDeconvolved ../ImageToClusterDeconvolved.cpp)
# add_executable(AnalizeCluster ../Analizecluster.cpp)
# add_executable(CreatePSF ../CreatePSF.cpp)
# add_executable(ImageToBT ../ImageToBT.cpp)

# すべての実行ファイルにライブラリをリンク
# set(EXECUTABLES CreatePSF ImageToBT AnalizeCluster ClusterToMicroTrack ImageToCluster MicroTrackToBaseTrack BT_merge BT_merge_robast Deconvolution MagnitudeAnalysis CalcurateFFCParam Basic_Preparation ImageToClusterDeconvolved)

set(EXECUTABLES mtbttest )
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
        ${ROOT_LIBS}
    )
    if (OpenMP_FOUND)
        target_link_libraries(${TARGET} OpenMP::OpenMP_CXX)
    endif()

    # テスト実行ファイルにヘッダーファイルの場所を伝える
    target_include_directories(${TARGET} 
        PRIVATE
        ${CMAKE_SOURCE_DIR}/../../include
        ${CMAKE_CURRENT_SOURCE_DIR}
    )
endforeach()