cmake_minimum_required(VERSION 3.12)
project(ImageLib VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
    ${CMAKE_SOURCE_DIR}/../include
)

# ImageLib のソースファイル
set(IMAGELIB_SOURCES
    ../src/ImageND.cpp
    ../src/Filter.cpp
    ../src/RawIO.cpp
    ../src/FlatField.cpp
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

# ライブラリ作成
add_library(ImageLib STATIC ${IMAGELIB_SOURCES})
add_library(ClusterLib STATIC ${CLUSTERLIB_SOURCES})
add_library(TrackLib STATIC ${TRACKLIB_SOURCES})
add_library(PCLLib STATIC ${PCLLIB_SOURCES})
add_library(MicroTrackLib STATIC ${MICROTRACK_SOURCES})
add_library(BaseTrackLib STATIC ${BASETRACK_SOURCES})

# テスト実行ファイルを作成
add_executable(Tracking_MT Tracking_MT.cpp)
add_executable(ClusterToMicroTrack ClusterToMicroTrack.cpp)
add_executable(ImageToCluster ImageToCluster.cpp)
add_executable(MicroTrackToBaseTrack MicroTrackToBaseTrack.cpp)
# テスト実行ファイルにライブラリをリンク
target_link_libraries(Tracking_MT
    PRIVATE
    ImageLib
    ClusterLib
    TrackLib
    PCLLib
    MicroTrackLib
    BaseTrackLib
    ${ROOT_LIBS}
)

target_link_libraries(ClusterToMicroTrack
    PRIVATE
    ImageLib
    ClusterLib
    TrackLib
    PCLLib
    MicroTrackLib
    BaseTrackLib
    ${ROOT_LIBS}
)

target_link_libraries(ImageToCluster
    PRIVATE
    ImageLib
    ClusterLib
    TrackLib
    PCLLib
    MicroTrackLib
    BaseTrackLib
    ${ROOT_LIBS}
)

target_link_libraries(MicroTrackToBaseTrack
    PRIVATE
    ImageLib
    ClusterLib
    TrackLib
    PCLLib
    MicroTrackLib
    BaseTrackLib
    ${ROOT_LIBS}
)

# テスト実行ファイルにヘッダーファイルの場所を伝える
target_include_directories(Tracking_MT PRIVATE
    ${CMAKE_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}
)