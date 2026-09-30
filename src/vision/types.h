#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

struct Object {
    std::vector<cv::Point> contour;  // object outline
    cv::Mat  mask;                   // black and white frame, white (255) pixels = obj
    cv::Rect box;                    // bounding rectangle
};

/* Tentative Data Types to store classification results*/
struct ColorResult { std::string name; float confidence; };
struct ShapeResult { std::string name; float confidence; };
struct Label       { std::string name; float confidence; };