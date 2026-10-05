#include "arm/Arm_Segment.hh"
#include "movement/movement_util.hh"
#include <iostream>
#include "i2c_driver.hh"

class I2CDriver;  // forward declaration

class ArmSegment {
  I2CDriver& driver;
  int servo_id;
  double min_angle;
  double max_angle;

public:
  ArmSegment(I2CDriver& driver, int id, double min, double max);

  bool moveTo(double angle) {
    if (angle < min_angle || angle > max_angle) {
      std::cerr << "Error: Angle " << angle << " is out of range for servo " << servo_id << "." << std::endl;
      return false;
    }

    I2CMessage move_servo = {servo_id, angle, 500.0};
    driver.submit_message(move_servo);
    return true;
  }
};