#include <iostream>
#include <cmath>
#include "arm/robot_arm.hh"
#include "movement/movement_util.hh"
#include "util.hh"

bool RobotArm::motionPlanning(double x, double y, double z) {
  printf("Calculating angles for the arm to reach position (%.2f, %.2f, %.2f)...\n", x, y, z);

  // Calculate Waist Angle
  double phi4 = 180 - (rad_to_deg(atan2(x, z)));

  // Get distance of target relative to arm base
  double origin_to_target_distance = sqrt(x * x + z * z);
  double& j = origin_to_target_distance;

  // Preset Wrist Pitch Angle based off target distance (Maybe make these distance thresholds into vars later)
  double wrist_pitch;

  if ((origin_to_target_distance > 0) && (origin_to_target_distance <= 6.5)) {
    wrist_pitch = deg_to_rad(-89);
  }
  else if ((origin_to_target_distance > 6.5) && (origin_to_target_distance < 9.5)) {
    wrist_pitch = deg_to_rad(-65);
  }
  else if (origin_to_target_distance >= 9.5) { // Needs testing. For now, remain at -65
    // wrist_pitch = deg_to_rad(0);
    wrist_pitch = deg_to_rad(-65);
  }
  else {
    std::cerr << "Error: Invalid target distance: " << origin_to_target_distance << std::endl;
    return false;
  }

  printf("Target distance: %.2f, Wrist pitch: %.2f\n", origin_to_target_distance, rad_to_deg(wrist_pitch));

  double L1           = UPPER_ARM_LENGTH;
  double L2           = FOREARM_LENGTH;
  double L3           = WRIST_LENGTH;

  // Calculate the position of the wrist (x_wrist, y_wrist)
  double x_wrist = j - L3 * cos(wrist_pitch);
  double y_wrist = y - L3 * sin(wrist_pitch);

  // Calculate components of shoulder angle phi1 (summation of theta12, theta13)
  double theta12 = rad_to_deg(atan2(y_wrist, x_wrist));
  double dist_to_wrist = sqrt(x_wrist * x_wrist + y_wrist * y_wrist);
  double theta13 = rad_to_deg(acos((L2 * L2 - L1 * L1 - dist_to_wrist * dist_to_wrist) / (-2 * L1 * dist_to_wrist)));

  // Final Robot Servo Angles
  double phi1 = 180 - (theta12 + theta13);
  double phi2 = 270 - (rad_to_deg(acos((dist_to_wrist * dist_to_wrist - L1 * L1 - L2 * L2) / (-2 * L1 * L2))));
  double theta2 = (theta12 + theta13) + (rad_to_deg(acos((dist_to_wrist * dist_to_wrist - L1 * L1 - L2 * L2) / (-2 * L1 * L2)))) - 180;
  double phi3 = 270 - ((180 - theta2) + rad_to_deg(wrist_pitch));

  
  printf("Calculated angles: Shoulder: %.2f, Elbow: %.2f, Wrist Pitch: %.2f, Waist: %.2f\n", phi1, phi2, phi3, phi4);

  moveTo(phi4, phi1, phi2, phi3, 90, 30); // navigates with claw open (TODO: determine whether claw angle should be preserved between MP calls)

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
    default:
      std::cerr << "Error: Invalid servo ID: " << servo_id << std::endl;
      return false;
  }
  return success;
}

void RobotArm::readSegment(int servo_id) {
  Position curr = driver.get_current_position();

  switch (servo_id) {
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


void RobotArm::closeClaw() {
  std::cout << "Closing claw" << std::endl;
  this->claw_closed = true;
  moveSegment(6, 140);
}

void RobotArm::openClaw() {
  std::cout << "Opening claw" << std::endl;
  this->claw_closed = false;
  moveSegment(6, 30);
}

void RobotArm::toggleClaw() {
  if (this->claw_closed) {
    moveSegment(6, 30);
    claw_closed = false;
  }
  else {
    moveSegment(6, 140);
    claw_closed = true;
  }
}
