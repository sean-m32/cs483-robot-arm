#include "camera.h"

Camera::Camera(int index) : cap_(index) {}

bool Camera::isOpen() const
{
    return cap_.isOpened();
}

bool Camera::read(cv::Mat& frame)
{
    if (!cap_.isOpened()) return false;
    cap_ >> frame;
    return !frame.empty();
}