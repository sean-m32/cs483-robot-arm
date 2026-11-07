/**
 * @file color_shape_detector_node.cpp
 * This ROS node finds objects by HSV color + contour shape, reads the depth at
 * the object's centroid, and publishes detection information to the `detections` topic.
 *
 * This node subscribes to the following topics:
 * - /camera/color/image_raw (sensor_msgs/Image) (color_topic)
 * - /camera/depth/image_raw (sensor_msgs/Image) (depth_topic, 16UC1 mm or 32FC1 m)
 * - /camera/color/camera_info (sensor_msgs/CameraInfo) (camera_info_topic)
 * This node publishes to the following topics:
 * - /detections (color_shape_detector/msg/DetectedObjectArray)
 * - /debug_image (sensor_msgs/Image)
 */

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <opencv2/opencv.hpp>
#include <opencv2/core.hpp>

#include "ament_index_cpp/get_package_share_directory.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/image_encodings.hpp"
#include "sensor_msgs/msg/camera_info.hpp"
#include "sensor_msgs/msg/image.hpp"

#include <cv_bridge/cv_bridge.hpp>

#include "color_shape_detector/msg/detected_object.hpp"
#include "color_shape_detector/msg/detected_object_array.hpp"
#include "color_shape_detector/shape_detection.hpp"

using std::string;

namespace {
  constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
}

class ColorShapeDetectorNode : public rclcpp::Node {
 public:
  ColorShapeDetectorNode() : rclcpp::Node("color_shape_detector") {
    //parameters

    // use config/ranges.json for color ranges
    string ranges_file = declare_parameter<string>("ranges_file", "");

    resize_width    = declare_parameter<int>("resize_width", 940);
    min_area        = declare_parameter<int>("min_contour_area", 400);
    min_solidity    = declare_parameter<double>("min_solidity", 0.88);

    patch_radius    = declare_parameter<int>("depth_patch_radius", 5);
    min_depth_m     = declare_parameter<double>("min_depth_m", 0.2);
    max_depth_m     = declare_parameter<double>("max_depth_m", 5.0);

    // max allowed timestamp gap between a color frame and the depth frame paired with it
    max_time_diff_s = declare_parameter<double>("max_time_diff_s", 1.0);
    // do we publish the debug_image topic?
    publish_debug   = declare_parameter<bool>("publish_debug_image", true);

    // color ranges
    if (ranges_file.empty()) {
      ranges_file = ament_index_cpp::get_package_share_directory("color_shape_detector") + "/config/ranges.json";
    }
    colors = csd::loadColors(ranges_file);

    if (colors.empty()) {
      throw std::runtime_error("No colors loaded from " + ranges_file);
    }

    // pub / sub
    // configure the Quality of Service (QoS)
    // default is good for camera streams -- drop frames when it doesn't arrive on time,
    // only keep a small handful of messages, etc.
    const auto sensor_qos = rclcpp::SensorDataQoS();

    depth_sub = create_subscription<sensor_msgs::msg::Image>(
      depth_topic, sensor_qos,
      [this](sensor_msgs::msg::Image::ConstSharedPtr msg) {
        std::lock_guard<std::mutex> lock(mutex);
        latest_depth = std::move(msg);
      });

    info_sub = create_subscription<sensor_msgs::msg::CameraInfo>(
      info_topic, sensor_qos,
      [this](sensor_msgs::msg::CameraInfo::ConstSharedPtr msg) {
        std::lock_guard<std::mutex> lock(mutex);
        latest_info = std::move(msg);
      });

    det_pub = create_publisher<color_shape_detector::msg::DetectedObjectArray>("detections", 10);
    debug_pub = create_publisher<sensor_msgs::msg::Image>("debug_image", rclcpp::QoS(5));

    color_sub = create_subscription<sensor_msgs::msg::Image>(
      color_topic, sensor_qos,
      [this](sensor_msgs::msg::Image::ConstSharedPtr msg) { colorCallback(std::move(msg)); });
  }

 private:
  // main loop 
  void colorCallback(sensor_msgs::msg::Image::ConstSharedPtr color_msg) {
    // retrieve the newest depth frame and intrinsics
    sensor_msgs::msg::Image::ConstSharedPtr depth_msg;
    sensor_msgs::msg::CameraInfo::ConstSharedPtr info_msg;

    {
      std::lock_guard<std::mutex> lock(mutex);
      depth_msg = latest_depth;
      info_msg = latest_info;
    }

    // convert ROS Image to OpenCV cv::Mat (ranges.json HSV values assume BGR2HSV)
    cv_bridge::CvImageConstPtr color_cv = cv_bridge::toCvShare(color_msg, sensor_msgs::image_encodings::BGR8);
    const cv::Mat& color_bgr = color_cv->image;

    // don't run the pipeline on a blank image
    if (color_bgr.empty()) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "Color image is empty");
      return;
    }
    // similarly, don't run the pipeline on a blank depth image
    if (!depth_msg) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 5000, "Depth image is empty");
      return;
    }

    // depth image (kept alive by depth_cv / depth_msg until the end of this function)
    cv_bridge::CvImageConstPtr depth_cv;
    cv::Mat depth_mat;
    double time_delta = std::abs((rclcpp::Time(color_msg->header.stamp) - rclcpp::Time(depth_msg->header.stamp)).seconds());

    // if the time delta is small enough, ignore storing depth image
    if (max_time_diff_s > 0.0 && time_delta > max_time_diff_s) {
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 5000,
        "Newest depth frame is %.3f s away from the color frame (limit %.3f s), skipping depth",
        time_delta, max_time_diff_s);
    }
    else {
      // store depth image
      depth_cv = cv_bridge::toCvShare(depth_msg);
      int type = depth_cv->image.type();
      
      // make sure the depth image has the right type
      if (type == CV_16UC1 || type == CV_32FC1) {
        depth_mat = depth_cv->image;
      }
      else {
        RCLCPP_ERROR_THROTTLE(
          get_logger(), *get_clock(), 5000,
          "Unsupported depth encoding '%s' (need 16UC1 in mm or 32FC1 in m).",
          depth_msg->encoding.c_str());
      }
    }

    // camera intrinsics (for the 3D position), scaled to the actual color image size
    bool have_intrinsics = false;
    double fx = 0, fy = 0, cx = 0, cy = 0;
    if (info_msg && info_msg->k[0] > 0.0 && info_msg->k[4] > 0.0) {
      const double sx = info_msg->width ? static_cast<double>(color_bgr.cols) / info_msg->width : 1.0;
      const double sy = info_msg->height ? static_cast<double>(color_bgr.rows) / info_msg->height : 1.0;
      fx = info_msg->k[0] * sx;
      cx = info_msg->k[2] * sx;
      fy = info_msg->k[4] * sy;
      cy = info_msg->k[5] * sy;
      have_intrinsics = true;
    }
    else if (!depth_mat.empty()) {
      RCLCPP_WARN_THROTTLE(
        get_logger(), *get_clock(), 5000,
        "No camera_info yet: depth_m will be set but distance_m and position will be NaN.");
    }

    // ---- same preprocessing as the original main(): resize, then BGR -> HSV
    cv::Mat work = color_bgr;
    double to_original = 1.0;  // multiply resized-image pixels by this to get original-image pixels
    if (resize_width > 0 && resize_width != color_bgr.cols) {
      work = csd::resizeImg(color_bgr, resize_width);
      to_original = static_cast<double>(color_bgr.cols) / work.cols;
    }
    cv::Mat hsv;
    cv::cvtColor(work, hsv, cv::COLOR_BGR2HSV);

    const bool want_debug = publish_debug && debug_pub->get_subscription_count() > 0;
    cv::Mat display;
    if (want_debug) {
      display = work.clone();
    }

    // detect, then attach depth
    color_shape_detector::msg::DetectedObjectArray out;
    out.header = color_msg->header;

    int tag_index = 0;
    for (const auto & color : colors) {
      for (const auto & det : csd::detectObjects(hsv, color, min_area, min_solidity)) {
        // Center in ORIGINAL color-image pixels (what the depth image and camera_info use).
        const int u = std::clamp(
          cv::saturate_cast<int>(det.center.x * to_original), 0, color_bgr.cols - 1);
        const int v = std::clamp(
          cv::saturate_cast<int>(det.center.y * to_original), 0, color_bgr.rows - 1);

        double depth_m = kNaN, distance_m = kNaN, px = kNaN, py = kNaN, pz = kNaN;
        if (!depth_mat.empty()) {
          const int du = std::min(
            depth_mat.cols - 1,
            static_cast<int>(u * static_cast<double>(depth_mat.cols) / color_bgr.cols));
          const int dv = std::min(
            depth_mat.rows - 1,
            static_cast<int>(v * static_cast<double>(depth_mat.rows) / color_bgr.rows));
          depth_m = sampleDepthMeters(depth_mat, du, dv);

          if (std::isfinite(depth_m) && have_intrinsics) {
            // Pinhole back-projection into the camera optical frame (x right, y down, z forward).
            pz = depth_m;
            px = (u - cx) * depth_m / fx;
            py = (v - cy) * depth_m / fy;
            distance_m = std::sqrt(px * px + py * py + pz * pz);
          }
        }

        color_shape_detector::msg::DetectedObject obj;
        obj.color = det.colorName;
        obj.shape = det.shape;
        obj.pixel_x = u;
        obj.pixel_y = v;
        obj.box_x = cvRound(det.box.x * to_original);
        obj.box_y = cvRound(det.box.y * to_original);
        obj.box_width = cvRound(det.box.width * to_original);
        obj.box_height = cvRound(det.box.height * to_original);
        obj.depth_valid = std::isfinite(depth_m);
        obj.depth_m = static_cast<float>(depth_m);
        obj.distance_m = static_cast<float>(distance_m);
        obj.position.x = px;
        obj.position.y = py;
        obj.position.z = pz;
        obj.num_corners = det.measurements.numCorners;
        obj.fine_corners = det.measurements.fineCorners;
        obj.aspect = static_cast<float>(det.measurements.aspect);
        obj.circularity = static_cast<float>(det.measurements.circularity);
        obj.solidity = static_cast<float>(det.measurements.solidity);
        out.objects.push_back(obj);

        if (want_debug) {
          std::ostringstream label;
          label << std::fixed << std::setprecision(2) << "px(" << u << "," << v << ")";
          if (obj.depth_valid) {
            label << "  z=" << depth_m << "m";
          } else {
            label << "  no depth";
          }
          if (std::isfinite(distance_m)) {
            label << "  d=" << distance_m << "m";
          }
          csd::drawDetectedObject(display, det, tag_index, label.str());
        }
        ++tag_index;
      }
    }

    // Always publish, even when empty, so listeners can tell "nothing seen" from "node is dead".
    det_pub->publish(out);

    if (want_debug) {
      debug_pub->publish(
        *cv_bridge::CvImage(color_msg->header, sensor_msgs::image_encodings::BGR8, display)
        .toImageMsg());
    }
  }

  // Median of the valid depth pixels in a (2r+1)^2 window, in meters. NaN if none are valid.
  // The median ignores the zero "no reading" holes and the odd noisy pixel.
  double sampleDepthMeters(const cv::Mat& depth, int u, int v) const {
    const int r0 = std::max(0, v - patch_radius);
    const int r1 = std::min(depth.rows - 1, v + patch_radius);
    const int c0 = std::max(0, u - patch_radius);
    const int c1 = std::min(depth.cols - 1, u + patch_radius);

    std::vector<float> samples;
    samples.reserve(static_cast<size_t>((r1 - r0 + 1) * (c1 - c0 + 1)));

    for (int r = r0; r <= r1; ++r) {
      for (int c = c0; c <= c1; ++c) {
        float m;
        if (depth.type() == CV_16UC1) {
          const ushort raw = depth.at<ushort>(r, c);
          if (raw == 0) {
            continue;  // 0 = no reading
          }
          m = raw * 0.001f;  // mm -> m
        } else {
          m = depth.at<float>(r, c);  // already meters
          if (!std::isfinite(m) || m <= 0.0f) {
            continue;
          }
        }
        if (m < min_depth_m || m > max_depth_m) {
          continue;
        }
        samples.push_back(m);
      }
    }

    if (samples.empty()) {
      return kNaN;
    }
    const auto mid = samples.begin() + samples.size() / 2;
    std::nth_element(samples.begin(), mid, samples.end());
    return *mid;
  }

  // members
  string color_topic = "/camera/color/image_raw", depth_topic = "/camera/depth/image_raw", info_topic = "/camera/color/camera_info";
  int resize_width{940}, min_area{400}, patch_radius{5};
  double min_solidity{0.88}, min_depth_m{0.2}, max_depth_m{5.0}, max_time_diff_s{1.0};
  bool publish_debug{true};
  bool size_warned{false};

  std::vector<csd::ColorRange> colors;

  std::mutex mutex;
  sensor_msgs::msg::Image::ConstSharedPtr latest_depth;
  sensor_msgs::msg::CameraInfo::ConstSharedPtr latest_info;

  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr color_sub, depth_sub;
  rclcpp::Subscription<sensor_msgs::msg::CameraInfo>::SharedPtr info_sub;
  rclcpp::Publisher<color_shape_detector::msg::DetectedObjectArray>::SharedPtr det_pub;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr debug_pub;
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv); // initialize ROS2 communications
  int rc = 0;
  try {
    rclcpp::spin(std::make_shared<ColorShapeDetectorNode>()); // spawn a thread running the ColorShapeDetectorNode
  }
  catch (const std::exception& e) {
    RCLCPP_FATAL(rclcpp::get_logger("color_shape_detector"), "%s", e.what()); // log any exceptions
    rc = 1; // return 1
  }
  rclcpp::shutdown(); // clean up the node
  return rc;
}
