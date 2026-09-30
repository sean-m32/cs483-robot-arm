#pragma once
#include <opencv2/opencv.hpp>

class Camera
{
public:
    explicit Camera(int index = 0);   // open the device
    bool isOpen() const;
    bool read(cv::Mat& frame);        // grabs one frame, returns false on failure

private:
    cv::VideoCapture cap_;
};