cmake_minimum_required(VERSION 3.12)
project(ImageLib VERSION 0.1.0 LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CUDA_STANDARD 16)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# ヘッダファイルの場所
include_directories(include)

#make library
add_library(ImageLib STATIC)

# ソースファイルを言語ごとにターゲットに追加
target_sources(ImageLib PRIVATE
    src/ImageND.cpp
    src/RawIO.cpp
    src/Filter.cpp
    src/FlatField.cpp
    src/Cluster.cpp
)
target_sources(ImageLib PRIVATE
    src/Filter.cu
)

# test（任意）
add_executable(test test/test.cpp)
target_link_libraries(test PRIVATE ImageLib)
