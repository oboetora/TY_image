#pragma once

#include "Image/ImageND.h"
#include <string>
#include <vector>

bool calculateLinearFFCParams(const std::string& FI_dir, int width, int height, int npoints, int nfiles_per_point, int bitDepth, bool littleEndian);

bool applyLinearFFC(ImageND& inputImage, const std::string& gainFile,const std::string& offsetFile);