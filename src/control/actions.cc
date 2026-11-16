#include "control/actions.hh"
#include <iostream>
#include "util.hh"
#include <cmath>

using std::cout;
using std::endl;
using std::isfinite;
using std::vector;
using cv::Size;

Actions::Actions(ArmSegment& base, Scanner& scanner,
                 ScanConfig config)
    : scanner_(scanner), base_(base), config_(config) {}

void Actions::setPickupRequest(const PickupRequest& request) {
  request_ = request;
  targetFound_ = false;
  target_ = {};
}

bool Actions::scan() {
  targetFound_ = false;
  target_ = {};
  if ((request_.shape.empty() && request_.color.empty()) ||
      config_.baseAngles.empty() || config_.settleMs < 0 || config_.discardFrames < 0) {
    cout << "Scan needs at least a shape or color, and valid configuration." << endl;
    return false;
  }
  for (double angle : config_.baseAngles) {
    if (!isfinite(angle) || angle < 0 || angle > 180) {
      cout << "Invalid scan base angle." << endl;
      return false;
    }
  }
  for (double angle : config_.baseAngles) {
    cout << "Scanning at base angle " << angle << endl;
    if (!base_.moveTo(angle)) return false;
    sleep_ms(config_.settleMs);

    vector<Detection> detections;
    Size frameSize;
    if (!scanner_.observe(detections, frameSize, config_.discardFrames)) {
      cout << "Scan failed: could not read camera frame." << endl;
      return false;
    }
    for (const auto& detection : detections) {
      const auto& box = detection.object.box;
      const double centerX = box.x + box.width / 2.0;
      const double centerY = box.y + box.height / 2.0;
      cout << "Saw " << detection.color.name << " " << detection.shape.name
           << "\nCenter of object (pixels): (" << centerX << ", " << centerY << ")"
           << "\nBounding box (pixels): x [" << box.x << ", " << box.x + box.width - 1
           << "], y [" << box.y << ", " << box.y + box.height - 1 << "]"
           << "\nBase angle: " << angle << " deg" << endl;
    }
    for (const auto& detection : detections) {
      const bool shapeMatches = request_.shape.empty() || detection.shape.name == request_.shape;
      const bool colorMatches = request_.color.empty() || detection.color.name == request_.color;
      if (shapeMatches && colorMatches) {
        target_ = ScanTarget{detection, frameSize, angle};
        targetFound_ = true;
        cout << "Target selected: " << detection.color.name << " " << detection.shape.name << endl;
        return true;
      }
    }
  }
  cout << "Scan complete: requested object not found." << endl;
  return false;
}

bool Actions::approach() {
  // Move closer to the focus object
  cout << "Implement Approach" << endl;
  return true;
}

bool Actions::inspect() {
  // Use vision elements to inspect the target from a closer point of view
  // Runs depth perception?
  cout << "Implement Inspect" << endl;
  return true;
}

bool Actions::orientForPickup() {
  // Claw is opened if not previously done so
  // Move arm so opened claw surrounds the object
  cout << "Implement Orient" << endl;
  return true;
}

bool Actions::closeClaw() {
  // Close the claw
  // Wait for grasping to finish
  // Determined through servo feedback? (read servo position data?)
  cout << "Implement Close Claw" << endl;
  return true;
}

bool Actions::returnToNeutralWithObject() {
  // Return to neutral position while object is held
  cout << "Implement Neutral w/ Object" << endl;
  return true;
}

bool Actions::moveToDropoff() {
  // Orient arm to delivery / relocation position
  cout << "Implement Dropoff" << endl;
  return true;
}

bool Actions::openClaw() {
  // Release object
  cout << "Implement Release" << endl;
  return true;
}

bool Actions::returnToStandby() {
  // Returns arm to neutral position
  // Enters standby mode awaiting new commands
  // Receives a command
    // Receives command parameters
    cout << "Implement Return" << endl;
  return true;
}

void Actions::onFault(State state) {
  // Possible error handling
  // Different actions may be needed depending on the state that failed
  cout << "Implement errror handling" << endl;
}
