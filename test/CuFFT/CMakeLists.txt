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

# CUDA Toolkit を検索 (cuFFT と CUDA を明示的に要求)
find_package(CUDA REQUIRED COMPONENTS cudart cufft)

if (CUDA_FOUND)
    message(STATUS "CUDA Toolkit found: ${CUDA_TOOLKIT_ROOT_DIR}")
    message(STATUS "CUDA_LIBRARIES: ${CUDA_LIBRARIES}")
    message(STATUS "CUDA_cuFFT_LIBRARY: ${CUDA_cufft_LIBRARY}")
    message(STATUS "CUDA_CUDA_LIBRARY: ${CUDA_CUDA_LIBRARY}")

    include_directories(
        ${CMAKE_SOURCE_DIR}/../../include
        ${CUDA_INCLUDE_DIRS}
    )

    # ImageLib のソースファイル
    set(IMAGELIB_SOURCES
        ../../src/ImageND.cpp
        ../../src/Filter.cpp
        ../../src/RawIO.cpp
        ../../src/FlatField.cpp
    )

    set(FFT_SOURCES
        ../../src/FFT/CuFFTWrapper.cpp
    )

    # ライブラリ作成
    add_library(ImageLib STATIC ${IMAGELIB_SOURCES})
    add_library(FFTLib STATIC ${FFT_SOURCES})

    # テスト実行ファイルを作成
    add_executable(test test.cpp)

    # テスト実行ファイルにライブラリをリンク
    target_link_libraries(test
        PRIVATE
        ImageLib
        ${CUDA_LIBRARIES}
        ${CUDA_cufft_LIBRARY}  # cuFFT ライブラリ
        ${CUDA_CUDA_LIBRARY}  # CUDA ライブラリ
        FFTLib
        ${ROOT_LIBS}
    )

    # テスト実行ファイルにヘッダーファイルの場所を伝える
    target_include_directories(test PRIVATE
        ${CMAKE_SOURCE_DIR}/../../include
        ${CMAKE_CURRENT_SOURCE_DIR}
    )
else()
    message(WARNING "CUDA Toolkit not found. Building without CUDA support.")
endif()