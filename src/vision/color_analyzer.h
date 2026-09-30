#pragma once
#include "types.h"

class ColorAnalyzer {
public:
    /* Thresholding values */
    /* Color Definitions */

    /* Function Methods */
    ColorResult analyze(const cv::Mat& frame, const Object& obj) const;

private:
    std::string classifyPixel(const cv::Vec3b& hsv) const;
};