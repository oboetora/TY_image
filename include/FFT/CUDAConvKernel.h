#pragma once

#include "Image/CUImageND.h"
#include <cuda_runtime.h>
#include <cufft.h>
#include <iostream>

namespace CUImageKernel{
    void WienerDeconvolution(ComplexF* data, ComplexF* kernel, ComplexF* noise, float signalPower, float epsilon, int width, int height, int depth);
}