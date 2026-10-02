#pragma once
#include "types.h"

class Renderer {
public:
    void draw(cv::Mat& img, const Detection& det, cv::Point tagOrigin = cv::Point(10, 10)) const;
private:
    cv::Point centerOf(const Object& obj) const;
};