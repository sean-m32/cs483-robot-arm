/**
 * @file arm_segment.hh
 * @brief Declares class for ArmSegment, and defines constraints for each arm
 */

#pragma once

#include "i2c_driver.hh"

#define WAIST_ANGLE_MIN 0
#define WAIST_ANGLE_MAX 186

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

/**
 * @brief Class declaration for ArmSegment
 * This class comprises only one segment of the arm. The aggregation of the six segments working together is the RobotArm class.
 */
class ArmSegment {
 public:
  /**
   * @brief Constructs a new ArmSegment object
   *
   * @param driver I2CDriver for controlling the arm
   * @param id Servo ID of this segment
   * @param min Minimum angle this segment can reach
   * @param max Maximum angle this segment can reach
   */
  ArmSegment(I2CDriver& driver, int id, double min, double max);

  /**
   * @brief Moves the segment to an angle
   *
   * @param angle Angle to move the servo to
   * @param execution_time How long to make the motion last, in milliseconds
   */
  bool move_to(double angle, double execution_time = 500);

  /**
   * @brief Checks if an angle is within the min/max angle constraints of this segment
   *
   * @param angle Angle to check bounds of
   */
  bool in_range(double angle);

 private:
  /**
   * @brief I2C driver for communications with the servo
   */
  I2CDriver& driver;

  /**
   * @brief Servo ID for this segment
   */
  uint8_t servo_id;

  /**
   * @brief Minimum angle for this segment
   */
  double min_angle;

  /**
   * @brief Maximum angle for this segment
   */
  double max_angle;
};
