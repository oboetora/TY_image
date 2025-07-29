#pragma once

#include "Image/ImageND.h"
#include <string>
#include <vector>

bool calc_linear_ffc_params(const std::string& fi_dir, int width, int height, int npoints, int nfiles_per_point, int bit_depth, bool is_little_endian);
bool apply_linear_ffc(ImageND& input_image, const std::string& gain_file, const std::string& offset_file);
bool calc_cubic_ffc_params(const std::string& fi_dir, int width, int height, int npoints, int nfiles_per_point, int bit_depth, bool is_little_endian);
ImageND apply_cubic_ffc(const ImageND& input_image,const std::string& param_dir);

