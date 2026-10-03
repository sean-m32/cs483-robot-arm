#include "arm/Robot_Arm.hh"
#include <iostream>

bool RobotArm::moveTo(double waist_angle, double shoulder_angle, double elbow_angle, double wrist_pitch_angle, double wrist_roll_angle, double claw_angle) {
  bool success = true;
  success &= waist.moveTo(waist_angle);
  success &= shoulder.moveTo(shoulder_angle);
  success &= elbow.moveTo(elbow_angle);
  success &= wrist_pitch.moveTo(wrist_pitch_angle);
  success &= wrist_roll.moveTo(wrist_roll_angle);
  success &= claw.moveTo(claw_angle);
  return success;
}

void RobotArm::readCurrentAngles(double& waist_angle, double& shoulder_angle, double& elbow_angle, double& wrist_pitch_angle, double& wrist_roll_angle, double& claw_angle) {
  printf("Reading current angles of the robot arm segments...\n");
}