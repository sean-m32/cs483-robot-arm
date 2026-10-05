#include <iostream>
#include <stdlib.h>
#include <sys/param.h>
#include <cmath>
#include "i2c_driver.hh"
#include "util.hh"
#include "movement/movement_util.hh"
#include "arm/Robot_Arm.hh"
#include "arm/Arm_Segment.hh"

int main() {
  I2CDriver driver;
  RobotArm arm(driver);
  arm.motionPlanning(5, -4, 0);
  printf("\nSuccessfully Ran test1.cc!\n");
}
