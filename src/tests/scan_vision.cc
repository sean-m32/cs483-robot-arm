#include <iostream>
#include "vision/scanner.h"

using std::cerr;
using std::cout;
using std::string;
using std::vector;
using cv::Size;

int main(int argc, char** argv) {
  if (argc != 4) {
    cerr << "Usage: " << argv[0] << " <camera-index-or-image> <shape> <color>\n";
    return 1;
  }
  const string shape = argv[2];
  const string color = argv[3];
  if (shape.empty() && color.empty()) {
    cerr << "Provide at least a shape or color. Use \"\" for either unused field.\n";
    return 1;
  }
  Camera camera{string(argv[1])};
  Scanner scanner(camera);
  if (!camera.isOpen() || !scanner.loadColors("src/vision/detection/colors.json")) return 1;
  vector<Detection> detections;
  Size frameSize;
  if (!scanner.observe(detections, frameSize, 5)) {
    cerr << "Could not read camera frame.\n";
    return 1;
  }
  for (const auto& detection : detections) {
    const auto& box = detection.object.box;
    const double centerX = box.x + box.width / 2.0;
    const double centerY = box.y + box.height / 2.0;
    cout << "Saw " << detection.color.name << " " << detection.shape.name
         << "\nCenter of object (pixels): (" << centerX << ", " << centerY << ")"
         << "\nBounding box (pixels): x [" << box.x << ", " << box.x + box.width - 1
         << "], y [" << box.y << ", " << box.y + box.height - 1 << "]"
         << "\nBase angle: unavailable (vision-only test)\n";
  }
  for (const auto& detection : detections) {
    const bool shapeMatches = shape.empty() || detection.shape.name == shape;
    const bool colorMatches = color.empty() || detection.color.name == color;
    if (shapeMatches && colorMatches) {
      cout << "Requested object found.\n";
      return 0;
    }
  }
  cout << "Requested object not found.\n";
  return 1;
}
