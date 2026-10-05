#pragma once
#include <cmath>
#include "Arm_Segment.hh"
#include "movement/movement_util.hh"
#include "util.hh"
#include "i2c_driver.hh"

class RobotArm {
  private:
    ArmSegment waist;
    ArmSegment shoulder;
    ArmSegment elbow;    
    ArmSegment wrist_pitch;
    ArmSegment wrist_roll;
    ArmSegment claw;
    I2CDriver& driver;

  public:
    RobotArm(I2CDriver& i2c_driver)
    : driver(i2c_driver),
      waist(1, ANGLE_MIN, ANGLE_MAX),
      shoulder(2, ANGLE_MIN, ANGLE_MAX),
      elbow(3, ANGLE_MIN, ANGLE_MAX),
      wrist_pitch(4, WRIST_PITCH, WRIST_PITCH),
      wrist_roll(5, ANGLE_MIN, ANGLE_MAX),
      claw(6, ANGLE_MIN, ANGLE_MAX) {}

    // Motion Planning IK : Currently just calculates angles for the arm to reach (x, y) position.
    bool motionPlanning(double x, double y, double z);

    bool moveTo(
        double waist_angle,
        double shoulder_angle,
        double elbow_angle,
        double wrist_pitch_angle,
        double wrist_roll_angle,
        double claw_angle);

    // Read the current angles of the robot arm segments
    void readCurrentAngles(
        double& waist_angle,
        double& shoulder_angle,
        double& elbow_angle,
        double& wrist_pitch_angle,
        double& wrist_roll_angle,
        double& claw_angle);
};