#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>

#include "rclcpp/rclcpp.hpp"

#include "color_shape_detector/arm_bridge.hpp"
#include "color_shape_detector/msg/detected_object_array.hpp"

using std::unique_ptr, std::make_unique, std::make_shared;
using std::vector;
using std::thread;
using std::string;

namespace csd_bridge {

struct DetectionReceiver::Impl {
  using Msg = color_shape_detector::msg::DetectedObjectArray;

  mutable std::mutex mutex;
  vector<Object> latest;
  std::chrono::steady_clock::time_point received_at;
  bool have_data{false};

  rclcpp::Node::SharedPtr node;
  rclcpp::Subscription<Msg>::SharedPtr sub;

  unique_ptr<rclcpp::executors::SingleThreadedExecutor> exec;
  thread thread;
};

DetectionReceiver::DetectionReceiver(int argc, char** argv, const string& topic) : impl_(new Impl) {
  // leave SIGTERM handling to the host program
  rclcpp::init(argc, argv, rclcpp::InitOptions(), rclcpp::SignalHandlerOptions::None);

  Impl* impl = impl_.get();

  impl->node = make_shared<rclcpp::Node>("arm_bridge");

  impl->sub = impl->node->create_subscription<Impl::Msg>(
    topic, 10,
    [impl](Impl::Msg::ConstSharedPtr msg) {
      // Convert outside the lock, so the lock is only held for a pointer swap.
      vector<Object> objs;
      objs.reserve(msg->objects.size());
      for (const auto& o : msg->objects) {
        Object c;
        c.color = o.color;
        c.shape = o.shape;
        c.pixel_x = o.pixel_x;
        c.pixel_y = o.pixel_y;
        c.depth_valid = o.depth_valid;
        c.depth_m = o.depth_m;
        c.distance_m = o.distance_m;
        c.x = o.position.x;
        c.y = o.position.y;
        c.z = o.position.z;
        objs.push_back(std::move(c));
      }
      std::lock_guard<std::mutex> lock(impl->mutex);
      impl->latest = std::move(objs);
      impl->received_at = std::chrono::steady_clock::now();
      impl->have_data = true;
    }
  );

  impl->exec = make_unique<rclcpp::executors::SingleThreadedExecutor>();
  impl->exec->add_node(impl->node);
  impl->thread = thread([impl] {impl->exec->spin();});
}

DetectionReceiver::~DetectionReceiver() {
  impl_->exec->cancel();
  if (impl_->thread.joinable()) {
    impl_->thread.join();
  }
  rclcpp::shutdown();
}

bool DetectionReceiver::latest(vector<Object>& out, int max_age_ms) const {
  std::lock_guard<std::mutex> lock(impl_->mutex);
  if (!impl_->have_data) {
    return false;
  }
  if (std::chrono::steady_clock::now() - impl_->received_at >
    std::chrono::milliseconds(max_age_ms)) {
    return false;
  }
  out = impl_->latest;
  return true;
}

}  // namespace csd_bridge
