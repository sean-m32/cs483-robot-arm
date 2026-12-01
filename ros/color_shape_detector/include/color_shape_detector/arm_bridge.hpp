/**
 * @file arm_bridge.hpp
 * Declares a class called DetectionReceiver that interfaces with the Color/Shape
 * Detector ROS node from a plain C++ program.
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
  /**
   * @brief Color name from `ranges.json`
   */
  std::string color;
  
  /**
   * @brief Shape name
   */
  std::string shape;
  
  /**
   * @brief Object center x-coordinate in pixels, from the camera's color image
   */
  int pixel_x = 0;

  /**
   * @brief Object center y-coordinate in pixels, from the camera's color image
   */
  int pixel_y = 0;

  /**
   * @brief If the fields `depth_m`, `distance_m`, `x`, `y`, and `z` aren't NaN
   */
  bool depth_valid = false;

  /**
   * @brief Distance from the camera to the object along the camera's Z-axis
   */
  double depth_m = 0;

  /**
   * @brief Straight-line distance from the camera to the object center
   */
  double distance_m = 0;

  /**
   * @brief X-coordinate of the object center relative to the camera, in meters
   * X=0 is at left side of image, positive X moves to the right
   */
  double x = 0;

  /**
   * @brief Y-coordinate of the object center relative to the camera, in meters
   * Y=0 is at top of the image, positive Y moves down
   */
  double y = 0;

  /**
   * @brief Z-coordinate of the object center relative to the camera, in meters
   * Z=0 is at the camera, positive Z moves away from the camera
   */
  double z = 0;
};

/**
 * @brief Spawns a lightweight ROS node that only subscribes to the "detections" topic.
 *
 * This class has a plain C++ interface to the Color Shape Detector ROS node that
 * allows programs that are not ROS nodes to subscribe to the "detections" topic.
 * There are no ROS includes/dependencies, as everything is in the shared library file `libarm_bridge.so`
 * Be sure to only create one DetectionReceiver object per process.
 */
class DetectionReceiver {
 public:
  /**
   * @brief Constructs a new DetectionReceiver, spawning a lightweight ROS node
   *
   * @param argc `main()` argument count
   * @param argv `main()` argument vector
   * @param topic The name of the topic to subscribe to
   */
  DetectionReceiver(int argc, char** argv, const std::string& topic = "detections");

  /**
   * @brief Shuts down the lightweight ROS node
   */
  ~DetectionReceiver();

  /**
   * @brief Copy constructor does not allow copies
   */
  DetectionReceiver(const DetectionReceiver&) = delete;

  /**
   * @brief Copy assignment operator does not allow copies
   */
  DetectionReceiver& operator=(const DetectionReceiver&) = delete;

  /**
   * @brief Copies the latest object detections into `out`
   *
   * @param out Vector where detections will be copied into
   * @param max_age_ms Maximum age in milliseconds for detections to be considered valid
   *
   * @returns `true` if data was copied into `out`, otherwise `false`
   *
   * If a detection message arrived within the last `max_age_ms`, copy objects into `out` and return true
   * If nothing has arrived yet, or the newest message is too old, do not modify `out` and return false
   */
  bool latest(std::vector<Object>& out, int max_age_ms) const;

 private:
  /**
   * @brief Struct with node implementation
   */
  struct Impl;

  /**
   * @brief Unique pointer to node implementation 
   */
  std::unique_ptr<Impl> impl_;
};

}  // namespace csd_bridge
