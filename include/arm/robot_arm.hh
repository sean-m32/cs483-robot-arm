#pragma once
#include <cmath>
#include "types.hh"
#include "arm_segment.hh"
#include "movement/movement_util.hh"
#include "util.hh"
#include "i2c_driver.hh"

class RobotArm {
 public:

  RobotArm(I2CDriver& i2c_driver)
    : driver(i2c_driver),
      waist(driver, 1, WAIST_ANGLE_MIN, WAIST_ANGLE_MAX),
      shoulder(driver, 2, SHOULDER_ANGLE_MIN, SHOULDER_ANGLE_MAX),
      elbow(driver, 3, ELBOW_ANGLE_MIN, ELBOW_ANGLE_MAX),
      wrist_pitch(driver, 4, WRIST_PITCH_ANGLE_MIN, WRIST_PITCH_ANGLE_MAX),
      wrist_roll(driver, 5, WRIST_ROLL_ANGLE_MIN, WRIST_ROLL_ANGLE_MAX),
      claw(driver, 6, CLAW_ANGLE_MIN, CLAW_ANGLE_MAX),
      claw_closed(false) {
    move_segment(6, 30);
  } 

  bool motion_plan(double x, double y, double z);

  bool move_to(
      double waist_angle,
      double shoulder_angle,
      double elbow_angle,
      double wrist_pitch_angle,
      double wrist_roll_angle,
      double claw_angle
  );

  void await(double waist_angle, double shoulder_angle, double elbow_angle, double wrist_pitch_angle, double wrist_roll_angle, double claw_angle);

  void await(Position pos);

  bool move_segment(int servo_id, double angle);

  Position read_current_angles();

  void read_segment(int servo_id);

  void home(bool claw_open = true);

  void toggle_claw();

  void close_claw();

  void open_claw();

  void interrupt();

 private:
  I2CDriver& driver;

  ArmSegment waist;
  ArmSegment shoulder;
  ArmSegment elbow;
  ArmSegment wrist_pitch;
  ArmSegment wrist_roll;
  ArmSegment claw;

  bool claw_closed;
};
