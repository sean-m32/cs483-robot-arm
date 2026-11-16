#include <iostream>
#include <stdlib.h>
#include <sys/param.h>
#include <cmath>
#include <sstream>
#include <string>
#include "i2c_driver.hh"
#include "util.hh"
#include "movement/movement_util.hh"
#include "arm/robot_arm.hh"
#include "arm/arm_segment.hh"

int main() {
  I2CDriver driver;
  RobotArm arm(driver);

  // arm.moveTo(90, 100, 100, 100, 45, 20); // Move to a safe starting position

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
      arm.motionPlanning(x, y, z);
    } else {
      printf("\nMotion planning canceled.\n");
    }
  }

  printf("Goodbye.\n");
  return 0;

}
