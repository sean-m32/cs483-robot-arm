#pragma once
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>
#include <string>

class Camera
{
public:
    bool loopVideo = true; // if given a video file, enable repetition

    explicit Camera(int index = 0); // device initialization
    explicit Camera(const std::string& path); // file initialization
    bool isOpen() const;
    bool read(cv::Mat& frame); // grabs one frame, returns false on failure

private:
    cv::VideoCapture cap_;
    cv::Mat still_; // used when the path was an image
    bool isStill_ = false;
    bool isFile_  = false; // used for looping lofic
};