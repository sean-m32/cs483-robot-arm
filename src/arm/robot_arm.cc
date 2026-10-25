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
  moveTo(phi4, phi1, phi2, phi3, 90, 130);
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

double RobotArm::getCurrentAngleOfSegment(int segment_id) { // enums later
  Position curr = driver.get_current_position();
  switch (segment_id) {
    case 1: return curr.angle_1; // Waist
    case 2: return curr.angle_2; // Shoulder
    case 3: return curr.angle_3; // Elbow
    case 4: return curr.angle_4; // Wrist Pitch
    case 5: return curr.angle_5; // Wrist Roll
    case 6: return curr.angle_6; // Claw
    default:
      std::cerr << "Error: Invalid segment ID " << segment_id << "." << std::endl;
      return -1.0; // Invalid segment ID
  }
}

// PID System for aligning arm (horizontally (servo 1) and vertically (servo 3)) with the object
void RobotArm::AlignWithObject(double frame_center_x, double frame_center_y, double object_x, double object_y) {
  double alignment_threshold = 5.0; // Define a threshold for alignment (in pixels)

  // PID parameters
  double Kp = 0.1; // Proportional gain
  double Ki = 0.01; // Integral gain
  double Kd = 0.05; // Derivative gain

  // Initialize PID variables
  double error_x = 0, error_y = 0;
  double integral_x = 0, integral_y = 0;
  double derivative_x = 0, derivative_y = 0;
  double previous_error_x = 0, previous_error_y = 0;

  // Control loop
  while (true) {
    // Calculate errors
    error_x = frame_center_x - object_x; // current_object_x should be updated with the latest detected x position of the object
    error_y = frame_center_y - object_y; // current_object_y should be updated with the latest detected y position of the object

    // Update integral and derivative terms
    integral_x += error_x;
    integral_y += error_y;
    derivative_x = error_x - previous_error_x;
    derivative_y = error_y - previous_error_y;

    // Calculate control signals
    double control_signal_x = Kp * error_x + Ki * integral_x + Kd * derivative_x;
    double control_signal_y = Kp * error_y + Ki * integral_y + Kd * derivative_y;

    // Update servo positions based on control signals
    waist.moveTo(getCurrentAngleOfSegment(1) + control_signal_x);
    elbow.moveTo(getCurrentAngleOfSegment(3) + control_signal_y);

    // Update previous errors
    previous_error_x = error_x;
    previous_error_y = error_y;

    // Break condition (e.g., when the arm is aligned within a certain threshold)
    if (std::abs(error_x) < alignment_threshold && std::abs(error_y) < alignment_threshold) {
      break;
    }

    // Sleep
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
  }
}
