# 実行方法: cmake ../test -DCMAKE_BUILD_TYPE=Release
# CMakeの最低バージョンを指定
cmake_minimum_required(VERSION 3.13)

project(MyProject CXX CUDA) # CUDA言語を追加

# C++とCUDAの標準を指定
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# --- パッケージを探す ---
find_package(Threads REQUIRED)
find_package(ROOT REQUIRED COMPONENTS Core Graf Hist)

# --- ImageLibライブラリを定義する ---
# 1. ヘッダー検索パスを追加
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# 2. ソースファイル群をリストアップ（.cpp と .cu の両方！）
file(GLOB SRC_CPP "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.cpp")
file(GLOB SRC_CUDA "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.cu")

# 3. "ImageLib" という名前のライブラリターゲットを作成
add_library(ImageLib STATIC ${SRC_CPP} ${SRC_CUDA})

# TeslaT4向け(lxplus-gpu用)
set_property(TARGET ImageLib PROPERTY CUDA_ARCHITECTURES "75")

# --- Google Benchmarkの導入 (FetchContentを使用) ---
include(FetchContent)
FetchContent_Declare(
  GoogleBenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.8.0 # 特定のバージョンを指定
)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Disable testing of benchmark library")
FetchContent_MakeAvailable(GoogleBenchmark)

# --- ベンチマーク実行ファイルの定義 ---
add_executable(run_benchmarks bench_filters.cpp)

target_link_libraries(run_benchmarks
  PRIVATE
  ImageLib          
  benchmark::benchmark
  Threads::Threads
  ${ROOT_LIBRARIES}
)
target_link_options(run_benchmarks PRIVATE -lstdc++fs)

# --- テスト実行ファイルの定義 ---
add_executable(filter_test filter_test.cpp)
target_link_libraries(filter_test PRIVATE ImageLib ${ROOT_LIBRARIES})

add_executable(ffc_test ffc_test.cpp)
target_link_libraries(ffc_test PRIVATE ImageLib ${ROOT_LIBRARIES})
target_link_options(ffc_test PRIVATE -lstdc++fs)