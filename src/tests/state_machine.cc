#include <iostream>

#include "arm/Robot_Arm.hh"
#include "control/Arm_State_Machine.hh"
#include "util.hh"
using std::cout, std::endl;

int main() {
  I2CDriver driver;
  RobotArm arm(driver);

  // Establish neutral position
  arm.moveToHomePosition();
  cout << "Arm moved to neutral position" << endl;
  sleep_ms(2000);

  Actions actions;
  ArmStateMachine machine(actions);

  // Run pickup instruction
  cout << "Starting pickup" << endl;
  if (!machine.runPickup()) {
    std::cerr << "Pickup failed.\n";
    return 1;
  }

  std::cout << "Pickup complete\n";
  return 0;
}
