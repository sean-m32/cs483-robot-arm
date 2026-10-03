#include "arm/Arm_Segment.hh"
#include "movement/movement_util.hh"
#include <iostream>

ArmSegment::ArmSegment(int id, double min_angle, double max_angle) : servo_id(id), min_angle(min_angle), max_angle(max_angle) {}

bool ArmSegment::moveTo(double angle) {
  if (angle < min_angle || angle > max_angle) {
    std::cerr << "Angle " << angle << " is out of range for servo " << servo_id << std::endl;
    return false;
  }
  int pos = angle_to_pos(angle);

  // Send the position to the servo using I2C
  return true;
}