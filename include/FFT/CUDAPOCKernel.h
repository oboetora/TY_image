#pragma once

#include "Image/CUImageND.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>

namespace CUImageKernel{
    void CrossSpectrum(ComplexF* data1, ComplexF* data2, ComplexF* output, int width, int height, int depth);
}