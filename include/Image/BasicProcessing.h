#pragma once

#include "Image/ImageND.h"
#include "utility.h"

void ZeroClear(ImageND& input, float threshold);
void BackgroundClear(ImageND& input);
void NormalizeImage(ImageND& input);
void NormalizeImageSum1(ImageND& input);
void ShiftCenter(ImageND& input);
void zaxis_shading_correction(ImageND& images);
float estimate_background(ImageND& input, int n);
void extract_top5percent(ImageND& input, size_t N);
