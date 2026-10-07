#include <iostream>
#include <stdlib.h>
#include <sys/param.h>
#include <cmath>
#include <sstream>
#include <string>
#include "util.hh"
#include "movement/movement_util.hh"

bool motionPlanning(double x, double y, double z) {
  printf("Calculating angles for the arm to reach position (%.2f, %.2f, %.2f)...\n", x, y, z);

  // Calculate Waist Angle
  double phi4 = 90 - (rad_to_deg(atan2(x, z)));
  double origin_to_target_distance = sqrt(x * x + z * z);
  double& j = origin_to_target_distance;
  printf("Origin to target distance (j): %.2f\n", origin_to_target_distance);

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

  return true;
}

int main() {
  std::string line;

  while (true) {
    printf("-----------------------------------------\n");
    printf("Enter target position (x y z), or 'q' to quit: ");

    if (!std::getline(std::cin, line)) {
      break;
    }

    std::istringstream input(line);
    std::string command;
    input >> command;

    if (command == "q" || command == "Q") {
      break;
    }

    std::istringstream coordinates(line);
    double x, y, z;
    std::string extra;

    if (!(coordinates >> x >> y >> z) || (coordinates >> extra)) {
      printf("Invalid input. Enter three numbers, or 'q' to quit.\n");
      continue;
    }

    printf("\nProceed Motion Planning for position (%.2f, %.2f, %.2f)?\n", x, y, z);
    printf("Enter 'y' to proceed or any other input to cancel: ");

    if (!std::getline(std::cin, line)) {
      break;
    }

    if (line == "y" || line == "Y") {
      printf("\n");
      motionPlanning(x, y, z);
    } else {
      printf("\nMotion planning canceled.\n");
    }
  }

  printf("Goodbye.\n");
  return 0;
}

