#pragma once
#include "types.h"

class ObjectFinder 
{
public:
    // what defines an object
    double minArea    = 500;   // size threshold 
    double minSolidity = 0.88; // contour area / convex-hull area; set to 0 to disable
    int    minSat     = 80;    // color saturation threshold
    int    minVal     = 50;    // brightness threshold
    int    cleanPasses = 2;    // erode/dilate loops to 'clean' image

    std::vector<Object> find(const cv::Mat& frame) const;
    cv::Mat makeMask(const cv::Mat& frame) const;
    
    /* Color based filtering to fortify object based identification*/
    cv::Mat clean(const cv::Mat& mask) const;   // opening then closing
    std::vector<Object> findInMask(const cv::Mat& cleanMask, cv::Size frameSize) const;
};