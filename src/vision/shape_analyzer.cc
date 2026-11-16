#include <opencv2/imgproc.hpp>
#include "vision/shape_analyzer.h"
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
    if (contour.size() < 3) return data;

    vector<Point> hull;
    convexHull(contour, hull);

    double perimeter = arcLength(hull, true);
    if (perimeter <= 0 || contourArea(hull) <= 0) return data;
    approxPolyDP(hull, data.approx, approxEpsilon * perimeter, true);
    data.numCorners = static_cast<int>(data.approx.size());

    vector<Point> fineApprox;
    approxPolyDP(hull, fineApprox, fineApproxEpsilon * perimeter, true);
    data.fineCorners = static_cast<int>(fineApprox.size());
    /* How much of the outline consists of long straight segments 
    Curves tend to have shorter segments, a straight edge is defined by percentage
    of perimeter covered*/
    for (size_t i = 0; i < fineApprox.size(); ++i) {
        double length = cv::norm(fineApprox[i] - fineApprox[(i + 1) % fineApprox.size()]);
        if (length > 0.1 * perimeter) {
            ++data.straightEdges;
            data.straightFraction += length / perimeter;
        }
    }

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

    // Tackles a problem caused by noise, noisy cube corners are very similar to cylinders
    // Multiple visible faces can leave extra long edges even with four coarse corners.
    if (data.straightEdges >= 5 && data.straightFraction >= straightFractionMin) {
        if (data.aspect < cubeAspectMax) return "cube";
        return "rect. prism";
    }
    // Check curved outlines as they can generate enough corners to 'approximate' other shapes
    if (data.circularity > roundCircMin && data.fineCorners >= 8 &&
        data.straightFraction < straightFractionMin)
    {
        if (data.aspect < sphereAspectMax) return "sphere";
        return "cylinder";
    }
    if (data.numCorners == 4) 
    {   // 2D figures
        if (data.aspect < squareAspectMax) return "square";
        return "cylinder/rectangle"; // cube has more corners
    }
    if (data.numCorners >= 6)
    {
        if (data.fineCorners < 8) {
            if (data.aspect < 1.2) return "cube";
            return "rect. prism";
        }
        return "cylinder";
    }
    return "unknown";
}