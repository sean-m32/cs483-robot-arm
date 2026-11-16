#include <opencv2/imgcodecs.hpp>
#include "vision/camera.h"
#include <algorithm>
#include <cctype>


bool hasVideoExtension(const std::string& path)
{
    size_t dot = path.find_last_of('.');
    if (dot == std::string::npos) return false;

    std::string ext = path.substr(dot);
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return std::tolower(c); });

    return ext == ".mp4" || ext == ".avi" || ext == ".mov" || ext == ".mkv";
}


Camera::Camera(int index) : cap_(index) {}

Camera::Camera(const std::string& path)
{
    if (!path.empty() && std::all_of(path.begin(), path.end(),
            [](unsigned char c) { return std::isdigit(c); })) {
        cap_.open(std::stoi(path));
        return;
    }
    
    bool isStream = path.rfind("http://", 0) == 0 || path.rfind("https://", 0) == 0;
    if (isStream || hasVideoExtension(path))
    {
        isFile_ = !isStream; // only local video files should loop at end of input
        cap_.open(path);
    } else 
    {
        isStill_ = true;
        still_ = cv::imread(path, cv::IMREAD_COLOR); // empty Mat if it failed
    }
}

bool Camera::isOpen() const
{
    if (isStill_) return !still_.empty();
    return cap_.isOpened();
}

bool Camera::read(cv::Mat& frame)
{
    if (isStill_) 
    {
        frame = still_; // static image every call
        return !frame.empty();
    }

    if (!cap_.isOpened()) return false;
    cap_ >> frame;

    // on video file, empty frames trigger the video to start from the beginning
    if (frame.empty() && isFile_ && loopVideo) {
        cap_.set(cv::CAP_PROP_POS_FRAMES, 0);
        cap_ >> frame;
    }
    return !frame.empty();
}
