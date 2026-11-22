#pragma once
#include "i2c_driver.hh"

/* Define each segment's maximum and minimum angles separately*/
#define WAIST_ANGLE_MIN 0
#define WAIST_ANGLE_MAX 180

#define SHOULDER_ANGLE_MIN 0 
#define SHOULDER_ANGLE_MAX 225

#define ELBOW_ANGLE_MIN 0 
#define ELBOW_ANGLE_MAX 225

#define WRIST_PITCH_ANGLE_MIN 0 
#define WRIST_PITCH_ANGLE_MAX 225

#define WRIST_ROLL_ANGLE_MIN 0 
#define WRIST_ROLL_ANGLE_MAX 180

#define CLAW_ANGLE_MIN 0 
#define CLAW_ANGLE_MAX 180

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
