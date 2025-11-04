cmake_minimum_required(VERSION 3.12)
project(ImageLib VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB THIRD_PARTY_INCLUDES "${CMAKE_SOURCE_DIR}/../../thirdparty/*/include")

include_directories(
    ${CMAKE_SOURCE_DIR}/../../include
    ${THIRD_PARTY_INCLUDES}
)


# ImageLib のソースファイル
set(IMAGELIB_SOURCES
    ../../src/ImageND.cpp
    ../../src/Filter.cpp
    ../../src/RawIO.cpp
)

set(VIEWERLIB_SOURCES
../../src/OpenGLViewer.cpp)

# ライブラリ作成
add_library(ImageLib STATIC ${IMAGELIB_SOURCES})
add_library(ViewerLib STATIC ${VIEWERLIB_SOURCES})

# テスト実行ファイルを作成
add_executable(test test.cpp)

# テスト実行ファイルにライブラリをリンク
target_link_libraries(test
    PRIVATE
    ImageLib
    ViewerLib
)

# テスト実行ファイルにヘッダーファイルの場所を伝える
target_include_directories(test PRIVATE
    ${CMAKE_SOURCE_DIR}/../../include
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${THIRD_PARTY_INCLUDES}
)