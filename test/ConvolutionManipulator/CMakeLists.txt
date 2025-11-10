# CMake configuration for ConvolutionManipulator tests
cmake_minimum_required(VERSION 3.13)

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../include)

# GoogleTestを取得して設定
include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.12.1
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# テスト実行ファイルの設定
add_executable(ConvolutionManipulator_test
  ConvolutionManipulator_test.cpp
  ${SRC_FILES}
)

target_link_libraries(ConvolutionManipulator_test
  PRIVATE
  GTest::gtest_main
  ${ROOT_LIBRARIES}
)