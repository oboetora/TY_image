cmake_minimum_required(VERSION 3.12)
project(ImageLib VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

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
)

# ライブラリ作成
add_library(ImageLib STATIC ${IMAGELIB_SOURCES})
add_library(ClusterLib STATIC ${CLUSTERLIB_SOURCES})

# テスト実行ファイルを作成
add_executable(test test.cpp)

# テスト実行ファイルにライブラリをリンク
target_link_libraries(test PRIVATE ImageLib ClusterLib)

# テスト実行ファイルにヘッダーファイルの場所を伝える
target_include_directories(test PRIVATE
    ${CMAKE_SOURCE_DIR}/../../include
    ${CMAKE_CURRENT_SOURCE_DIR}
)