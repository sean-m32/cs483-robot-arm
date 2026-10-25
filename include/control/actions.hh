#pragma once

#include <string>
#include <vector>
#include "vision/scanner.h"
#include "arm/arm_segment.hh"

enum class State;

// Empty fields are ignored; at least one must be set.
struct PickupRequest {
  std::string shape;
  std::string color;
};

struct ScanConfig {
  // Base positions to check during scan, in degrees.
  std::vector<double> baseAngles = {80, 90, 100};
  int settleMs = 1000;
  int discardFrames = 5;
};

struct ScanTarget {
  Detection detection;
  cv::Size frameSize;
  double baseAngle = 0.0;
};

class Actions {
public:
  Actions(ArmSegment& base, Scanner& scanner,
          ScanConfig config = {});
  void setPickupRequest(const PickupRequest& request);
  bool targetFound() const { return targetFound_; }
  // Check targetFound() before reading this result.
  const ScanTarget& target() const { return target_; }

  bool scan();
  bool approach();
  bool inspect();
  bool orientForPickup();
  bool closeClaw();
  bool returnToNeutralWithObject();
  bool moveToDropoff();
  bool openClaw();
  bool returnToStandby();
  void onFault(State failed_state);

private:
  Scanner& scanner_;
  ArmSegment& base_;
  ScanConfig config_;
  PickupRequest request_;
  ScanTarget target_;
  bool targetFound_ = false;
};
