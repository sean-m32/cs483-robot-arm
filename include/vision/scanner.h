#pragma once

#include "vision/camera.h"
#include "vision/color_analyzer.h"
#include "vision/object_finder.h"
#include "vision/shape_analyzer.h"

// Gets detections without opening a vision window
class Scanner {
public:
  explicit Scanner(Camera& camera) : camera_(camera) {}
  bool loadColors(const std::string& path) { return colors_.loadColors(path); }
  bool observe(std::vector<Detection>& detections, cv::Size& frameSize,
               int discardFrames = 0);
private:
  Camera& camera_;
  ColorAnalyzer colors_;
  ObjectFinder finder_;
  ShapeAnalyzer shapes_;
};
