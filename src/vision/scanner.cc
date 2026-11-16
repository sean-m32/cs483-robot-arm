#include <opencv2/imgproc.hpp>
#include "vision/scanner.h"
#include <utility>

using std::move;
using std::vector;
using cv::Mat;
using cv::Size;

bool Scanner::observe(vector<Detection>& detections, Size& frameSize,
                      int discardFrames) {
  detections.clear();
  frameSize = {};
  Mat frame;
  // Skip some old frames after moving. Might still need tuning.
  for (int i = 0; i <= discardFrames; ++i) {
    if (!camera_.read(frame) || frame.empty()) return false;
  }
  Mat resized;
  const double scale = 640.0 / frame.cols;
  cv::resize(frame, resized, Size(), scale, scale, cv::INTER_AREA);
  frameSize = resized.size();
  const Mat mask = finder_.clean(colors_.anyColorMask(resized));
  for (auto& object : finder_.findInMask(mask, frameSize)) {
    Detection detection;
    detection.object = move(object);
    detection.color = colors_.analyze(resized, detection.object);
    detection.shape = shapes_.analyze(resized, detection.object);
    detections.push_back(move(detection));
  }
  return true;
}
