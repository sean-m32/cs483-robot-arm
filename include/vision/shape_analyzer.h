#pragma once
#include "types.h"

class ShapeAnalyzer {
public:
    /* Thresholding values*/
    double approxEpsilon   = 0.02;   // approxPolyDP tolerance, as a fraction of hull perimeter
    double fineApproxEpsilon = 0.0075; // finer tolerance for detecting curved edges
    double straightFractionMin = 0.88; // Minimum percentage covered by 'straight' sides, meant to distinguish cuboids from cylinders
    double cubeAspectMax = 1.4; // perspective on cube can distort the silhouette
    double squareAspectMax = 1.1;    // 4 corners & aspect below this -> "square"
    double roundCircMin    = 0.7;    // circularity above this, with curved edges -> round shape
    double sphereAspectMax = 1.1;    // round and aspect below this -> "sphere", else "cylinder"

    /* Function Methods */
    ShapeResult analyze(const cv::Mat& frame, const Object& obj) const;

private:
    ShapeMeasurements measure(const std::vector<cv::Point>& contour) const;
    std::string classify(const ShapeMeasurements& m) const;
};