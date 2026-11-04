#pragma once
#include <cmath>
#include "arm_segment.hh"
#include "movement/movement_util.hh"
#include "util.hh"
#include "i2c_driver.hh"

class RobotArm {
  private:
    I2CDriver& driver;
    ArmSegment waist;
    ArmSegment shoulder;
    ArmSegment elbow;    
    ArmSegment wrist_pitch;
    ArmSegment wrist_roll;
    ArmSegment claw;
    bool claw_closed;

  public:
    RobotArm(I2CDriver& i2c_driver)
    : driver(i2c_driver),
      waist(driver, 1, ANGLE_MIN, ANGLE_MAX),
      shoulder(driver, 2, ANGLE_MIN, ANGLE_MAX),
      elbow(driver, 3, ANGLE_MIN, ANGLE_MAX),
      wrist_pitch(driver, 4, ANGLE_MIN, ANGLE_MAX),
      wrist_roll(driver, 5, ANGLE_MIN, ANGLE_MAX),
      claw(driver, 6, ANGLE_MIN, ANGLE_MAX) {}

    // Calculates arm position to reach 3D-coordinate relative to the arm's base (shoulder joint)
    bool motionPlanning(double x, double y, double z);

    bool moveTo(
        double waist_angle,
        double shoulder_angle,
        double elbow_angle,
        double wrist_pitch_angle,
        double wrist_roll_angle,
        double claw_angle);

    bool moveSegment(int servo_id, double angle);

    // Read the current angles of the robot arm segments
    void readSegment(int servo_id);

    void closeClaw();
    void openClaw();
    void toggleClaw();

    void moveToHomePosition() {
      moveTo(90, 45, 90, 170, 90, 130);
    }
};