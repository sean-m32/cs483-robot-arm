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

  public:
    RobotArm(I2CDriver& i2c_driver)
    : driver(i2c_driver),
      waist(driver, 1, ANGLE_MIN, ANGLE_MAX),
      shoulder(driver, 2, ANGLE_MIN, ANGLE_MAX),
      elbow(driver, 3, ANGLE_MIN, ANGLE_MAX),
      wrist_pitch(driver, 4, ANGLE_MIN, ANGLE_MAX),
      wrist_roll(driver, 5, ANGLE_MIN, ANGLE_MAX),
      claw(driver, 6, ANGLE_MIN, ANGLE_MAX) {}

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

    void moveToHomePosition() {
      moveTo(90, 45, 90, 170, 90, 130);
    }

    double getCurrentAngleOfSegment(int segment_id);

    void AlignWithObject(double frame_center_x, double frame_center_y, double object_x, double object_y);
};