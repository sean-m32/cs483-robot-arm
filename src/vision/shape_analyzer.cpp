#include "shape_analyzer.h"
#include <algorithm>
using std::vector, cv::Point, cv::convexHull, cv::arcLength,
cv::approxPolyDP, cv::RotatedRect, cv::minAreaRect,
std::max, std::min, cv::contourArea, std::string;

ShapeResult ShapeAnalyzer::analyze(const cv::Mat& /*frame*/, const Object& obj) const
{
    ShapeResult result;
    result.measurements = measure(obj.contour);
    result.name = classify(result.measurements);
    return result;
}

// shapeData()
ShapeMeasurements ShapeAnalyzer::measure(const std::vector<cv::Point>& contour) const
{
    //shape measurements
    ShapeMeasurements data;

    vector<Point> hull;
    convexHull(contour, hull);

    double perimeter = arcLength(hull, true);
    approxPolyDP(hull, data.approx, approxEpsilon * perimeter, true);
    data.numCorners = static_cast<int>(data.approx.size());

    RotatedRect rect = minAreaRect(hull);
    double w = rect.size.width, h = rect.size.height;
    data.aspect = max(w, h) / min(w, h);

    double area = contourArea(hull);
    data.circularity = 4 * CV_PI * area / (perimeter * perimeter);

    return data;
}

// classifyShape()
string ShapeAnalyzer::classify(const ShapeMeasurements& data) const
{
    if (data.numCorners == 4) 
    {   // 2D figures
        if (data.aspect < squareAspectMax) return "square";
        return "cylinder/rectangle"; // cube has more corners
    }
    if (data.numCorners == 6) return "cube";

    if (data.circularity > roundCircMin) 
    {
        if (data.aspect < sphereAspectMax) return "sphere";
        return "cylinder";
    }
    return "unknown";
}