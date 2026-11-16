#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>
#include "vision/color_analyzer.h"
#include <iostream>
using std::string, cv::FileStorage, std::cerr, std::endl, std::vector,
cv::FileNode, cv::Mat, cv::inRange, cv::bitwise_or,
cv::Rect, cv::cvtColor, cv::countNonZero, cv::bitwise_and;

bool ColorAnalyzer::loadColors(const string& path) // NEED TO REDO
{
    colors_.clear();

    FileStorage colorFile(path, FileStorage::READ);
    if (!colorFile.isOpened()) {
        cerr << "Could not open file " << path << endl;
        return false;
    }

    for (const FileNode& node : colorFile["colors"]) {
        ColorRange c;
        node["name"] >> c.name;

        for (const FileNode& r : node["ranges"]) {
            vector<int> v;
            r >> v;                       // reads one [lowH, lowS, lowV, highH, highS, highV]
            if (v.size() != 6) continue;  // skip malformed rows
            c.ranges.push_back({ cv::Scalar(v[0], v[1], v[2]),
                                 cv::Scalar(v[3], v[4], v[5]) });
        }
        colors_.push_back(c);
    }
    return !colors_.empty();
}

// Simplified maskBasedOnColor(). Part of the original functionality is taken by objectfinder
// Returns mask of the image for the designated color
// no longer cleans the image
Mat ColorAnalyzer::maskFor(const Mat& hsv, const ColorRange& color) const
{
    Mat result = Mat::zeros(hsv.size(), CV_8UC1);
    for (const auto& r : color.ranges) {
        Mat partial;
        inRange(hsv, r.first, r.second, partial); //first is lower bound, second is upper bound
        bitwise_or(result, partial, result);
    }
    return result;
}

/*Creates a mask of the of the colors in our list
Critical in filtering 'object' noise from an object first approach*/
Mat ColorAnalyzer::anyColorMask(const Mat& frame) const
{
    Mat hsv;
    cvtColor(frame, hsv, cv::COLOR_BGR2HSV);
    Mat result = Mat::zeros(hsv.size(), CV_8UC1);
    for (const ColorRange& color : colors_)
        bitwise_or(result, maskFor(hsv, color), result);
    return result;
}

// Determine the dominant color, or label multiple significant colors on one object.
ColorResult ColorAnalyzer::analyze(const cv::Mat& frame, const Object& obj) const
{
    ColorResult result;
    result.name = "unknown";

    // Work within an object's bounding box
    Rect roi = obj.box & Rect(0, 0, frame.cols, frame.rows);
    if (roi.area() == 0 || obj.mask.empty()) return result;

    Mat hsv;
    cvtColor(frame(roi), hsv, cv::COLOR_BGR2HSV);
    Mat objMask = obj.mask(roi);

    int objPixels = countNonZero(objMask);
    if (objPixels == 0) return result;

    vector<string> significantColors;

    for (const ColorRange& color : colors_) {
        Mat inColor, overlap;
        inColor = maskFor(hsv, color);
        bitwise_and(inColor, objMask, overlap);

        float fraction = static_cast<float>(countNonZero(overlap)) / objPixels;
        if (fraction >= minColorFraction && fraction > 0)
            significantColors.push_back(color.name);
        if (fraction > result.confidence) {
            result.confidence = fraction;
            result.name = color.name;
        }
    }

    if (significantColors.size() > 1) {
        result.name = significantColors.front();
        for (size_t i = 1; i < significantColors.size(); ++i)
            result.name += "/" + significantColors[i];
    } else if (result.confidence < minFraction) {
        result.name = "unknown";
    }
    return result;
}