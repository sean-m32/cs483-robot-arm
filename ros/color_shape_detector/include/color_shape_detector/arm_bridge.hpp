/**
 * @file arm_bridge.hpp
 * This file contains a plain C++ interface to the Color Shape Detector ROS Node's "detections" topic, specifically 
 * for programs that are not ROS nodes and aren't built with CMake.
 *
 * This file requires no ROS includes (all function dependencies live in the shared library file `libarm_bridge.so`).
 * `libarm_bridge.so` is compiled by colcon with the rest of the Color Shape Detector ROS Node. Installing this file
 * simply requires adding this include path and linking in libarm_bridge.so.
 *
 * This file defines a class called DetectionReceiver. Only create one DetectionReceiver per process.
 */
#pragma once

#include <memory>
#include <string>
#include <vector>

namespace csd_bridge {

/**
 * @brief Stores object data including camera coordinates, distance, color, and shape
 */
struct Object {
  std::string color;       // name from ranges.json, e.g. "red"
  std::string shape;       // "cylinder", "cube", "rect. prism", "rectangle/square", ...
  int pixel_x = 0;         // object center, pixels of the camera's native color image
  int pixel_y = 0;
  bool depth_valid = false;  // false -> the fields below are NaN
  double depth_m = 0;      // distance along the camera's optical axis (Z), meters
  double distance_m = 0;   // straight-line distance camera -> object center, meters
  double x = 0;            // 3D position of the center in the camera optical frame, meters:
  double y = 0;            //   x right, y down, z forward
  double z = 0;
};

/**
 * @brief Spawns a lightweight ROS node that only subscribes to the "detections" topic
 */
class DetectionReceiver {
 public:
  DetectionReceiver(int argc, char** argv, const std::string& topic = "detections");
  ~DetectionReceiver();

  DetectionReceiver(const DetectionReceiver&) = delete;
  DetectionReceiver& operator=(const DetectionReceiver&) = delete;

  /**
   * @brief Copies the latest object detections into `out`
   * @returns `true` if data was copied into `out`, otherwise `false`
   *
   * If a detection message arrived within the last `max_age_ms`, copy objects into `out` and return true
   * If nothing has arrived yet, or the newest message is too old, do not modify `out` and return false
   *
   */
  bool latest(std::vector<Object> & out, int max_age_ms) const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace csd_bridge
