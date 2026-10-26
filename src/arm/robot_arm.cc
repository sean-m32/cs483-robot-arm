#include <iostream>
#include <cmath>
#include "arm/robot_arm.hh"
#include "movement/movement_util.hh"
#include "util.hh"

bool RobotArm::motionPlanning(double x, double y, double z) {
  printf("Calculating angles for the arm to reach position (%.2f, %.2f, %.2f)...", x, y, z);

  // Calculate Waist Angle
  double phi4 = 180 - (rad_to_deg(atan2(x, z)));
  double origin_to_target_distance = sqrt(x * x + z * z);
  double& j = origin_to_target_distance;

  // For now, we will just calculate the angles for the arm to reach (x, y) position in 2D space.
  double wrist_pitch  = origin_to_target_distance > 6.5 ? deg_to_rad(-65) : deg_to_rad(-89);
  double L1           = UPPER_ARM_LENGTH;
  double L2           = FOREARM_LENGTH;
  double L3           = WRIST_LENGTH;

  printf("Wrist pitch angle: %.2f degrees\n", rad_to_deg(wrist_pitch));
  // Calculate the position of the wrist (x_wrist, y_wrist)
  double x_wrist = j - L3 * cos(wrist_pitch);
  double y_wrist = y - L3 * sin(wrist_pitch);
  printf("\nWrist position: (%.2f, %.2f)\n", x_wrist, y_wrist);

  // Angle of wrist relative to the shoulder
  double theta12 = rad_to_deg(atan2(y_wrist, x_wrist));
  double dist_to_wrist = sqrt(x_wrist * x_wrist + y_wrist * y_wrist);
  double theta13 = rad_to_deg(acos((L2 * L2 - L1 * L1 - dist_to_wrist * dist_to_wrist) / (-2 * L1 * dist_to_wrist)));
  printf("Theta12: %.2f, Theta13: %.2f\n", theta12, theta13);

  // Shoulder angle
  double phi1 = 180 - (theta12 + theta13);
  double phi2 = 270 - (rad_to_deg(acos((dist_to_wrist * dist_to_wrist - L1 * L1 - L2 * L2) / (-2 * L1 * L2))));
  double theta2 = (theta12 + theta13) + (rad_to_deg(acos((dist_to_wrist * dist_to_wrist - L1 * L1 - L2 * L2) / (-2 * L1 * L2)))) - 180;
  double phi3 = 270 - ((180 - theta2) + rad_to_deg(wrist_pitch));

  

  printf("Calculated angles: Shoulder: %.2f, Elbow: %.2f, Wrist Pitch: %.2f, Waist: %.2f\n", phi1, phi2, phi3, phi4);
  moveTo(phi4, phi1, phi2, phi3, 90, 180); // navigate to position with claw open

  return true;
}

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

bool RobotArm::moveSegment(int servo_id, double angle) {
  bool success = true;
  switch(servo_id) {
    case 1:
      success &= waist.moveTo(angle);
      break;
    case 2:
      success &= shoulder.moveTo(angle);
      break;
    case 3:
      success &= elbow.moveTo(angle);
      break;
    case 4:
      success &= wrist_pitch.moveTo(angle);
      break;
    case 5:
      success &= wrist_roll.moveTo(angle);
      break;
    case 6:
      success &= claw.moveTo(angle);
      break;
  }
  return success;
}

void RobotArm::readCurrentAngles(double& waist_angle, double& shoulder_angle, double& elbow_angle, double& wrist_pitch_angle, double& wrist_roll_angle, double& claw_angle) {
  Position curr = driver.get_current_position();
  for (int i = 1; i <= 6; ++i) {
    switch (i) {
    case 1:
      printf("Current position of servo 1 (waist): %f\n", curr.angle_1);
      break;
    case 2:
      printf("Current position of servo 2 (shoulder): %f\n", curr.angle_2);
      break;
    case 3:
      printf("Current position of servo 3 (elbow): %f\n", curr.angle_3);
      break;
    case 4:
      printf("Current position of servo 4 (wrist pitch): %f\n", curr.angle_4);
      break;
    case 5:
      printf("Current position of servo 5 (wrist roll): %f\n", curr.angle_5);
      break;
    case 6:
      printf("Current position of servo 6 (claw): %f\n", curr.angle_6);
      break;
    }
  }
}
