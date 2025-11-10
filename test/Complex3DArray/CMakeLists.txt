# CMake for Complex3DArray test
# This file expects variables from parent test/CMakeLists.txt:
#  - SRC_FILES (project src files)
#  - ROOT_LIBRARIES
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../../include)

add_executable(Complex3DArray_test
  Complex3DArray_test.cpp
  ${SRC_FILES}
)

target_link_libraries(Complex3DArray_test PRIVATE ${ROOT_LIBRARIES})
target_link_options(Complex3DArray_test PRIVATE -lstdc++fs)
