#include <iostream>
#include <cmath>

#include "arm/arm_segment.hh"
#include "movement/movement_util.hh"
#include "i2c_driver.hh"
#include "util.hh"

ArmSegment::ArmSegment(I2CDriver& driver, int id, double min, double max)
  : driver(driver), servo_id(id), min_angle(min), max_angle(max) {}

bool ArmSegment::move_to(double angle, double execution_time) {
  if (!in_range(angle)) {
    std::cerr << "Error: Angle " << angle << " is out of range for servo " << static_cast<int>(servo_id) << "." << std::endl;
    return false;
  }

  I2CMessage move_servo = {servo_id, angle, execution_time};
  driver.submit_message(move_servo);
  return true;
}

bool ArmSegment::in_range(double angle) {
  return std::isfinite(angle) && angle >= min_angle && angle <= max_angle;
}
