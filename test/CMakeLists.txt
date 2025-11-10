# 実行方法: cmake ../test -DCMAKE_BUILD_TYPE=Release
# CMakeの最低バージョンを指定
cmake_minimum_required(VERSION 3.13)

# ベンチマーク用のプロジェクト名を定義
project(MyProjectBenchmarks CXX)

# C++の標準を指定 (C++17以上を推奨)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

find_package(ROOT REQUIRED COMPONENTS Core Graf Hist)
include_directories(${ROOT_INCLUDE_DIRS})

# --- プロジェクト本体のソースコードとヘッダーを取り込む ---
# 1. includeディレクトリをヘッダー検索パスに追加
#    ${CMAKE_CURRENT_SOURCE_DIR} はこのCMakeLists.txtがある場所 (test/) を指す
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# 2. srcディレクトリにある全ての.cppファイルをコンパイル対象に加える
file(GLOB SRC_FILES "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.cpp")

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
# 1. 実行ファイル名を "run_benchmarks" とする
# 2. ソースファイルとして bench_filters.cpp と プロジェクト本体のcppファイル群(${SRC_FILES})を指定
add_executable(run_benchmarks
  bench_filters.cpp
  ${SRC_FILES}
)

# 3. 実行ファイルにGoogle Benchmarkライブラリをリンクする
#    pthreadも必要
target_link_libraries(run_benchmarks
  PRIVATE
  benchmark::benchmark
  Threads::Threads
  ${ROOT_LIBRARIES}
)
target_link_options(run_benchmarks PRIVATE -lstdc++fs)

add_executable(filter_test
  filter_test.cpp
  ${ROOT_LIBRARIES}
  ${SRC_FILES}
)
target_link_libraries(filter_test PRIVATE ${ROOT_LIBRARIES})

add_executable(ffc_test
  ffc_test.cpp
  ${ROOT_LIBRARIES}
  ${SRC_FILES}
)
target_link_libraries(ffc_test PRIVATE ${ROOT_LIBRARIES})
target_link_options(ffc_test PRIVATE -lstdc++fs)

add_subdirectory(Complex3DArray)
add_subdirectory(ConvolutionManipulator)

