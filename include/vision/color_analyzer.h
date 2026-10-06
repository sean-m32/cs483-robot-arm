#pragma once
#include "types.h"

struct ColorRange {
    std::string name;
    std::vector<std::pair<cv::Scalar, cv::Scalar>> ranges;
};

class ColorAnalyzer {
public:
    /* Thresholding values */
    float minFraction = 0.5; // percentage covered to be considered x color
    float minColorFraction = 0.2; // minimum coverage for each color in a multicolor label
    /* Color Definitions */
    bool loadColors(const std::string& path);
    cv::Mat anyColorMask(const cv::Mat& frame) const;

    /* Function Methods */
     ColorResult analyze(const cv::Mat& frame, const Object& obj) const;

private:
    std::vector<ColorRange> colors_;
    cv::Mat maskFor(const cv::Mat& hsv, const ColorRange& color) const;
};