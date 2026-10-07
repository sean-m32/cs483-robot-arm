#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

/* A blob found in the frame, before it has been labeled */
struct Object {
    std::vector<cv::Point> contour;  // object outline
    cv::Mat  mask;                   // black and white frame, white (255) pixels = obj
    cv::Rect box;                    // bounding rectangle
};

/* Result of color classification; confidence is the dominant color's pixel fraction,
   including when name lists multiple colors (for example, "red/green"). */
struct ColorResult { std::string name; float confidence = 0.0f; };

struct ShapeMeasurements {
    std::vector<cv::Point> approx;
    int    numCorners  = 0;
    int    fineCorners = 0; // finer approximation reveals curved edges
    int    straightEdges = 0;
    double straightFraction = 0.0; // percentage of the perimeter covered by straight edges
    double aspect      = 0.0;
    double circularity = 0.0;
};

/* Result of shape classification */
struct ShapeResult {
    std::string name;
    float confidence = 1.0;
    ShapeMeasurements measurements;
};

/* One fully labeled object */
struct Detection {
    Object      object;
    ColorResult color;
    ShapeResult shape;
};