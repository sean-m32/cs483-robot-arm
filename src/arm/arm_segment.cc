#include "arm/arm_segment.hh"
#include "movement/movement_util.hh"
#include <iostream>
#include <cmath>
#include "i2c_driver.hh"

ArmSegment::ArmSegment(I2CDriver& driver, int id, double min, double max)
    : driver(driver), servo_id(id), min_angle(min), max_angle(max) {}

bool ArmSegment::moveTo(double angle, double execution_time) {
    if (!inRange(angle)) {
      std::cout << "Error: Angle " << angle << " is out of range for servo " << servo_id << "." << std::endl;
      return false;
    }

    I2CMessage move_servo = {servo_id, angle, execution_time};
    driver.submit_message(move_servo);
    return true;
}

bool ArmSegment::inRange(double angle) {
  return std::isfinite(angle) && angle >= min_angle && angle <= max_angle;
}
