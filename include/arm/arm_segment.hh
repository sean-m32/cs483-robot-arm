#pragma once
#include "i2c_driver.hh"

class ArmSegment {
  private:
    I2CDriver& driver;
    uint8_t servo_id;
    double min_angle;
    double max_angle;

  public:
    ArmSegment(I2CDriver& driver, int id, double min, double max);
    bool moveTo(double angle, double execution_time = 500);
    bool inRange(double angle);
};
