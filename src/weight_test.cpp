#include <iostream>
#include <stdlib.h>
#include <cstring>
#include <csignal>
#include <cmath>
#include <unistd.h>
#include <algorithm>
#include <thread>
#include <chrono>
#include <unordered_map>


#include "i2c_driver.hh"
#include "util.hh"
#include "arm/robot_arm.hh"
#include "movement/movement_util.hh"
#include "color_shape_detector/arm_bridge.hpp"

// Camera mount relative to the wrist-pitch axis (inches) -- measure these on the arm


I2CDriver driver;
bool sigint_caught = false;

void handle_sigint(int sig) {
  sigint_caught = true;
  std::cout << "Signal " << strsignal(sig) << " caught. Exiting..." << std::endl;
  driver.set_interrupted();
  sleep(3);
  exit(1);
}

// Transform a point from the camera optical frame (meters; x right, y down, z forward)
// into the motionPlanning frame (inches; origin at the shoulder, y up), using the pose
// the arm was in when the frame was captured.
static void cameraToArm(const Position& q, double cx, double cy, double cz,
                        double& X, double& Y, double& Z) {
  // Forward kinematics in the arm's vertical plane (r = horizontal out, h = up), inverted from motionPlanning
  // DC: We get the angles of all phis relative to the global x-axis
  double a1 = deg_to_rad(180 - q.angle_2);       // upper arm
  double a2 = a1 + deg_to_rad(90 - q.angle_3);   // forearm
  double p  = a2 + deg_to_rad(90 - q.angle_4);   // claw / optical axis

  // Get unit vectors for x and y for the wrist segment
  double ur = cos(p),  uh = sin(p);              // along the claw
  double nr = -sin(p), nh = cos(p);              // "top" of the claw (= image up)

  // Get the position of the camera (x and y components)
  double r_cam = UPPER_ARM_LENGTH * cos(a1) + FOREARM_LENGTH * cos(a2) + CAM_ALONG * ur + CAM_UP * nr; //CAM_ALONG = wrist segment length up to camera
  double h_cam = UPPER_ARM_LENGTH * sin(a1) + FOREARM_LENGTH * sin(a2) + CAM_ALONG * uh + CAM_UP * nh;

  // Get the distance of target from the base (sum of the camera distance and the calculated distance of the target)
  cx *= M_TO_IN;
  cy *= M_TO_IN;
  cz *= M_TO_IN;
  double r   = r_cam + cz * ur - cy * nr;        // z_cam along the claw, y_cam = -top
  double h   = h_cam + cz * uh - cy * nh;
  double lat = cx;                               // right of the arm's plane; flip if the arm reaches the mirror side

  // Rotate out of the arm plane by the waist (inverse of phi4 = 180 - atan2(x, z))
  double psi = deg_to_rad(180 - q.angle_1);
  X = r * sin(psi) + lat * cos(psi);
  Z = r * cos(psi) - lat * sin(psi);
  Y = h;
}

// Sort reds into left bucket, everything else to right bucket
// Red bucket: (0, -3, -5) RIGHT
int main(int argc, char** argv) {

  signal(SIGINT, handle_sigint);

  // ----------------------------------------------------------------------------------------
    /*
      Priority value vector [ RELOCATE THIS LOGIC LATER ]
        Bucket1 - Every shape and color weight for each 
        Bucket2
    */

    std::unordered_map<std::string, int> bucket1;
    std::unordered_map<std::string, int> bucket2;

    // Populate buckets with all object traits, weights. Initalize all weights to zero
    std::vector<std::string> traits = {
      "red", "blue", "green", "yellow", "cylinder", "cube", "rect. prism",
      "sphere", "rectangle/square", "unknown"
    };

    for (auto i: traits) {
      bucket1.insert({i, 0});     
      bucket2.insert({i, 0});     
    }

    std::string user_input_weight;
    // [Cmd interface implementation] Set the weights from user input values
    for (auto i: traits) {
      std::cout << "Bucket1: Provide weight value for  " << i << ": ";
      while(true) {
        std::cin >> user_input_weight;
        if (std::stoi(user_input_weight) < 0) {
          std::cout << "Invalid weight value. Please retry." << std::endl;
          continue;
        } else {
          // set value
          bucket1[i] = std::stoi(user_input_weight);
          break;
        }
      }
    }

    for (auto i: traits) {
      std::cout << "Bucket2: Provide weight value for  " << i << ": ";
      while(true) {
        std::cin >> user_input_weight;
        if (std::stoi(user_input_weight) < 0) {
          std::cout << "Invalid weight value. Please retry." << std::endl;
          continue;
        } else {
          // set value
          bucket2[i] = std::stoi(user_input_weight);
          break;
        }
      }
    }

    // ----------------------------------------------------------------------------------------

  RobotArm arm(driver);

  sleep(3);

  // Start at some home position overlooking workspace 
  arm.moveToHomePosition();

  csd_bridge::DetectionReceiver ros(argc, argv);
  std::vector<csd_bridge::Object> objs;
  csd_bridge::Object object;
  Position detect_pose;
  bool found = false;

  // Get first detected object 'o' 
  while (!found && !sigint_caught) {
    if (!ros.latest(objs, 200)) {
      std::cout << "No recent detection message" << std::endl;
    }
    else {
      std::cout << "Objs size: " << objs.size() << std::endl;
      for (const auto& o : objs) {
        if (!o.depth_valid || !std::isfinite(o.x) || !std::isfinite(o.y) || !std::isfinite(o.z)) continue;
        object = o;
        // Pose the frame was taken in; the arm is stationary while waiting
        detect_pose = driver.get_current_position();
        found = true;
        break;
      }
      if (!found) std::cout << "No valid detections" << std::endl;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }

  if (!found) return 0;

  for (const auto& o : objs) {
    std::cout << o.color << " " << o.shape << " distance " << o.distance_m << " m camera-frame (" << o.x << ", " << o.y << ", " << o.z << ")\n";
  }

  double X, Y, Z;

  // Transform object coords wrt to base
  cameraToArm(detect_pose, object.x, object.y, object.z, X, Y, Z);
  Y = -5.2;
  std::cout << "Object in arm frame (in): (" << X << ", " << Y << ", " << Z << ")" << std::endl;

  
  double reach = std::hypot(X, Z); // Check if within reach
  if (reach > MAX_REACH) {
    std::cout << "  Object reach: " << reach << std::endl;
    std::cout << "  Object too far" << std::endl;
  }
  else {
    // Position towards object
    std::cout << "Reaching for object" << std::endl;
    arm.motionPlanning(X, Y, Z);
    sleep(3);


    // Prompt user for input 'y' to proceed with grabbing the object, 'n' to skip, or 'q' to quit
    char user_input;
    while (true) {
      std::cout << "Proceed to grab object? (y): ";
      std::cin >> user_input;
      if (user_input == 'y' || user_input == 'Y') {
        break;
      } else {
        continue;
      }
    }


    // Grab Object
    std::cout << "Attempting to grab object!" << std::endl;
    // arm.closeClaw();

    // Arm fails to grab object (return to home and scan)
    /* 
      if (!arm.grabObject()) { 
        // Return to home and rescan
        arm.moveToHomePosition();
      }
    */
    sleep(1);


    // Reset to a home position, make sure object still grabbed
    arm.moveTo(90, 135, 90, 10, 90, driver.get_current_position().angle_6);

    while (true) {
      std::cout << "Proceed to relocate object? (y): ";
      std::cin >> user_input;
      if (user_input == 'y' || user_input == 'Y') {
        break;
      } else {
        continue;
      }
    }
    // Determine where to relocate object
    /*
      if (object.color == "red") {
        std::cout << "Detected Red Object. Moving to left!" << std::endl;
        arm.motionPlanning(0, -3, 5);
      }
      else {
        std::cout << "Detected non-redObject. Moving to right!" << std::endl;
        arm.motionPlanning(0, -3, -5);
      }

      // Drop object into "bucket"
      sleep(1);
      std::cout << "Calling openClaw" << std::endl;
      arm.openClaw();
    */
    int total_weight_bucket1;
    int total_weight_bucket2;

    auto calc_total_weight = [](const csd_bridge::Object& detection, std::unordered_map<std::string, int>& bucket) {
      return (bucket[detection.shape] + bucket[detection.color]); 
    };

    total_weight_bucket1 = calc_total_weight(object, bucket1);
    total_weight_bucket2 = calc_total_weight(object, bucket2);

    if (total_weight_bucket1 > total_weight_bucket2) {
      // Drop Left
      arm.motionPlanning(0, -3, 5);
    }
    else {
      // Drop Right
      arm.motionPlanning(0, -3, -5);
    }

    // Reset to home position
    arm.moveToHomePosition();
  }

  return 0;
}
