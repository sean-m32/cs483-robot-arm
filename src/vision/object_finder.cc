#include <opencv2/imgproc.hpp>
#include "vision/object_finder.h"
using std::vector, cv::Mat;

Mat ObjectFinder::makeMask(const cv::Mat& frame) const 
{
    // Use HSV to separate color from brightness
    Mat hsv, mask;
    cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);

    // keep pixels that pass thresholds
    cv::inRange(hsv, cv::Scalar(0,   minSat, minVal),
                cv::Scalar(179, 255, 255),mask);

    // Removes small objects by shrinking, then enlargens the remaining objects
    mask = clean(mask);
    return mask;
}

Mat ObjectFinder::clean(const cv::Mat& mask) const
{
    Mat out;
    cv::erode (mask, out, cv::Mat(), cv::Point(-1, -1), cleanPasses);
    cv::dilate(out,  out, cv::Mat(), cv::Point(-1, -1), cleanPasses);
    // Fill small gaps after opening, including seams between colored faces.
    cv::dilate(out, out, cv::Mat(), cv::Point(-1, -1), cleanPasses);
    cv::erode (out, out, cv::Mat(), cv::Point(-1, -1), cleanPasses);
    return out;
}

vector<Object> ObjectFinder::findInMask(const cv::Mat& cleanMask, cv::Size frameSize) const
{
    vector<Object> objects;
    vector<vector<cv::Point>> contours;
    cv::findContours(cleanMask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto& c : contours)
    {
        double area = cv::contourArea(c);
        if (area < minArea) continue;
        if (minSolidity > 0) {
            vector<cv::Point> hull;
            cv::convexHull(c, hull);
            double hullArea = cv::contourArea(hull);
            if (hullArea <= 0 || area / hullArea < minSolidity) continue;
        }
        Object obj;
        obj.contour = c;
        obj.box = cv::boundingRect(c);
        obj.mask = Mat::zeros(frameSize, CV_8UC1);
        cv::drawContours(obj.mask, vector<vector<cv::Point>>{c}, -1, 255, cv::FILLED);
        objects.push_back(std::move(obj));
    }
    return objects;
}

vector<Object> ObjectFinder::find(const Mat& frame) const
{
    return findInMask(makeMask(frame), frame.size());
}