#include "object_finder.h"
using std::vector;

cv::Mat ObjectFinder::makeMask(const cv::Mat& frame) const 
{
    // Use HSV to separate color from brightness
    cv::Mat hsv, mask;
    cv::cvtColor(frame, hsv, cv::COLOR_BGR2HSV);

    // keep pixels that pass thresholds
    cv::inRange(hsv, cv::Scalar(0,   minSat, minVal),
                cv::Scalar(179, 255, 255),mask);

    // Removes small objects by shrinking, then enlargens the remaining objects
    cv::erode (mask, mask, cv::Mat(), cv::Point(-1, -1), cleanPasses);
    cv::dilate(mask, mask, cv::Mat(), cv::Point(-1, -1), cleanPasses);
    return mask;
}

vector<Object> ObjectFinder::find(const cv::Mat& frame) const 
{
    vector<Object> objects;
    cv::Mat mask = makeMask(frame);

    // Trace the outlines of the white 'blobs' in the frame
    vector<vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    for (const auto& c : contours)
    {
        if (cv::contourArea(c) < minArea) continue;   // size threshold
        Object obj;
        obj.contour = c;
        obj.box     = cv::boundingRect(c);

        // Mask for this object, can be used to isolate the object from the original frame
        obj.mask = cv::Mat::zeros(frame.size(), CV_8UC1);
        cv::drawContours(obj.mask, vector<vector<cv::Point>>{c},
                         -1, 255, cv::FILLED);

        objects.push_back(std::move(obj));
    }
    return objects;
}