#include <iostream>
#include "arm/robot_arm.hh"
#include "control/actions.hh"
#include "util.hh"

using std::cerr;
using std::cout;
using std::string;

//Test the scan function, run from root folder
int main(int argc, char** argv) {
  if (argc != 4) {
    cerr << "Usage: " << argv[0] << " <camera-index> <shape> <color>\n";
    return 1;
  }
  const string shape = argv[2];
  const string color = argv[3];
  if (shape.empty() && color.empty()) {
    cerr << "Provide at least a shape or color. Use \"\" for either unused field.\n";
    return 1;
  }
  Camera camera{string(argv[1])};
  Scanner scanner(camera);
  if (!camera.isOpen() || !scanner.loadColors("src/vision/detection/colors.json")) return 1;

  I2CDriver driver;
  RobotArm arm(driver);
  // Home Pose, verify angles are safe
  if (!arm.moveTo(90, 45, 90, 170, 90, 130)) return 1;
  sleep_ms(2000);
  // Servo 1 moves the base.
  ArmSegment base(driver, 1, ANGLE_MIN, ANGLE_MAX);
  Actions actions(base, scanner);
  actions.setPickupRequest({shape, color});
  if (!actions.scan()) {
    cerr << "Scan failed or target was not found.\n";
    return 1;
  }
  cout << "Scan finished. Arm stays at the target viewing pose; pickup is not run.\n";
  return 0;
}
