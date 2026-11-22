#pragma once
#include <cmath>
#include "types.hh"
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
      waist(driver, 1, WAIST_ANGLE_MIN, WAIST_ANGLE_MAX),
      shoulder(driver, 2, SHOULDER_ANGLE_MIN, SHOULDER_ANGLE_MAX),
      elbow(driver, 3, ELBOW_ANGLE_MIN, ELBOW_ANGLE_MAX),
      wrist_pitch(driver, 4, WRIST_PITCH_ANGLE_MIN, WRIST_PITCH_ANGLE_MAX),
      wrist_roll(driver, 5, WRIST_ROLL_ANGLE_MIN, WRIST_ROLL_ANGLE_MAX),
      claw(driver, 6, CLAW_ANGLE_MIN, CLAW_ANGLE_MAX),
      claw_closed(false) {
        moveSegment(6, 30);
      } 

    // Calculates arm position to reach 3D-coordinate relative to the arm's base (shoulder joint)
    bool motionPlanning(double x, double y, double z);

    bool moveTo(
        double waist_angle,
        double shoulder_angle,
        double elbow_angle,
        double wrist_pitch_angle,
        double wrist_roll_angle,
        double claw_angle
    );

    void await(double waist_angle, double shoulder_angle, double elbow_angle, double wrist_pitch_angle, double wrist_roll_angle, double claw_angle);

    bool moveSegment(int servo_id, double angle);

    // Read the current angles of the robot arm segments
    Position readCurrentAngles(
        double& waist_angle,
        double& shoulder_angle,
        double& elbow_angle,
        double& wrist_pitch_angle,
        double& wrist_roll_angle,
        double& claw_angle);
    void readSegment(int servo_id);

    void moveToHomePosition(bool claw_open = true) {
     	if (claw_open)
        	moveTo(90, 35, 195, 180, 45, 40);
    	else
	        moveTo(90, 35, 195, 180, 45, driver.get_current_position().angle_6);
    }

    void toggleClaw();
    void closeClaw();
    void openClaw();
    void interrupt() {
      this->driver.set_interrupted();
    }

};
