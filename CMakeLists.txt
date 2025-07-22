cmake_minimum_required(VERSION 3.12)
project(ImageLib VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ヘッダファイルの場所
include_directories(include)

# ソースファイル（srcはサブディレクトリなし）
set(SOURCES
    src/ImageND.cpp
    src/Filter.cpp
    src/RawIO.cpp
    src/FlatField.cpp
    src/Cluster.cpp
)
# ライブラリ作成
add_library(ImageLib STATIC ${SOURCES})

# test（任意）
add_executable(test test/test.cpp)
target_link_libraries(test PRIVATE ImageLib)
