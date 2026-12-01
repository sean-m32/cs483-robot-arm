#include <iostream>
#include <cmath>
#include <algorithm>
#include "arm/robot_arm.hh"
#include "movement/movement_util.hh"
#include "util.hh"

using std::abs;

bool RobotArm::motion_plan(double x, double y, double z) {
  printf("Calculating angles for the arm to reach position (%.2f, %.2f, %.2f)...\n", x, y, z);

  Position curr = driver.get_current_position();

  // Calculate Waist Angle
  // atan2(0, 0) is undefined; directly overhead, any waist angle works, so keep the current one
  double phi4 = (x == 0 && z == 0) ? curr.angle_1
                                   : 180 - (rad_to_deg(atan2(x, z))) + 2;
  double origin_to_target_distance = sqrt(x * x + z * z);
  double& j = origin_to_target_distance;

  // Calculate the angles for the arm to reach (x, y) position in 2D space
  double L1 = UPPER_ARM_LENGTH;
  double L2 = FOREARM_LENGTH;
  double L3 = WRIST_LENGTH;

  // Solve shoulder/elbow/wrist for one wrist pitch; false if unreachable or any joint is out of range
  auto solve = [&](double pitch_deg, double& phi1, double& phi2, double& phi3) {
    // Calculate the position of the wrist (x_wrist, y_wrist)
    double pitch_rad = deg_to_rad(pitch_deg);
    double x_wrist = j - L3 * cos(pitch_rad);
    double y_wrist = y - L3 * sin(pitch_rad);
    double dist_to_wrist = sqrt(x_wrist * x_wrist + y_wrist * y_wrist);
    if (dist_to_wrist < 1e-6 || dist_to_wrist < std::abs(L1 - L2) || dist_to_wrist > L1 + L2) return false;

    // Angle of wrist relative to the shoulder
    double theta12 = rad_to_deg(atan2(y_wrist, x_wrist));
    double cos_theta13 = std::clamp((L1 * L1 + dist_to_wrist * dist_to_wrist - L2 * L2) / (2 * L1 * dist_to_wrist), -1.0, 1.0);
    double theta13 = rad_to_deg(acos(cos_theta13));
    double cos_elbow = std::clamp((L1 * L1 + L2 * L2 - dist_to_wrist * dist_to_wrist) / (2 * L1 * L2), -1.0, 1.0);
    double elbow_interior = rad_to_deg(acos(cos_elbow));

    phi1 = 180 - (theta12 + theta13);
    phi2 = 270 - elbow_interior;
    double theta2 = (theta12 + theta13) + elbow_interior - 180;
    phi3 = 270 - ((180 - theta2) + pitch_deg);
    return shoulder.in_range(phi1) && elbow.in_range(phi2) && wrist_pitch.in_range(phi3);
  };

  // Prefer a steep pitch (claw pointing down), then search outward for the nearest pitch that works
  double preferred_pitch = j > 8.3 ? -35.0 : -75.0;
  double phi1 = 0, phi2 = 0, phi3 = 0;
  bool found = false;
  for (int step = 0; step <= 90 && !found; ++step) {
    for (int sign : {1, -1}) {
      double pitch = preferred_pitch + sign * step;
      if (pitch < -90 || pitch > 0) continue;
      if (solve(pitch, phi1, phi2, phi3)) {
        printf("Wrist pitch angle: %.2f degrees\n", pitch);
        found = true;
        break;
      }
    }
  }
  if (!found) {
    printf("Target (%.2f, %.2f, %.2f) is unreachable at any wrist pitch.\n", x, y, z);
    return false;
  }

  printf("Calculated angles: Shoulder: %.2f, Elbow: %.2f, Wrist Pitch: %.2f, Waist: %.2f\n", phi1, phi2, phi3, phi4);
  // Keep the current wrist roll and claw so a held object isn't dropped
  return move_to(phi4, phi1, phi2, phi3, curr.angle_5, curr.angle_6);
}

bool RobotArm::motion_plan(Point target) {
  return this->motion_plan(target.x, target.y, target.z);
}

bool RobotArm::move_to(double waist_angle, double shoulder_angle, double elbow_angle, double wrist_pitch_angle, double wrist_roll_angle, double claw_angle) {
  bool success = true;
  if (!waist.in_range(waist_angle) || !shoulder.in_range(shoulder_angle) ||
      !elbow.in_range(elbow_angle) || !wrist_pitch.in_range(wrist_pitch_angle) ||
      !wrist_roll.in_range(wrist_roll_angle) || !claw.in_range(claw_angle)) {
    printf("Rejected pose (%.2f, %.2f, %.2f, %.2f, %.2f, %.2f): out of range. No servos moved.\n",
            waist_angle, shoulder_angle, elbow_angle, wrist_pitch_angle, wrist_roll_angle, claw_angle);
    return false;
  }

  wrist_pitch.move_to(wrist_pitch_angle, 750);
  waist.move_to(waist_angle, 750);
  shoulder.move_to(shoulder_angle, 750);
  elbow.move_to(elbow_angle, 750);
  wrist_roll.move_to(wrist_roll_angle, 750);
  claw.move_to(claw_angle, 750);

  this->await({waist_angle, shoulder_angle, elbow_angle, wrist_pitch_angle, wrist_roll_angle, claw_angle});

  return true;
}

void RobotArm::await(Position target) {
  // while every angle is more than 2 degrees out of range
  for(int waited = 0; waited < AWAIT_MS; waited+= AWAIT_POLL_MS) {
    Position curr = this->driver.get_current_position();

    if(abs(target.angle_1 - curr.angle_1) > MAX_ERROR || abs(target.angle_2 - curr.angle_2) > MAX_ERROR
          || abs(target.angle_3 - curr.angle_3) > MAX_ERROR || abs(target.angle_4 - curr.angle_4) > MAX_ERROR
          || abs(target.angle_5 - curr.angle_5) > MAX_ERROR || abs(target.angle_6 - curr.angle_6) > MAX_ERROR) {
      sleep_ms(AWAIT_POLL_MS);
    }
    else break;
  }
}

Position RobotArm::read_current_angles() {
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
  return curr;
}

// How long a servo gets to start moving before its command is resent, and how many resends to try
#define MOVE_START_MS 400
#define MOVE_RETRIES 2

static double& angle_of(Position& p, int servo_id) {
  switch (servo_id) {
    case 1: return p.angle_1;
    case 2: return p.angle_2;
    case 3: return p.angle_3;
    case 4: return p.angle_4;
    case 5: return p.angle_5;
    default: return p.angle_6;
  }
}

bool RobotArm::move_segment(int servo_id, double angle) {
  ArmSegment* segments[] = {&waist, &shoulder, &elbow, &wrist_pitch, &wrist_roll, &claw};
  if (servo_id < 1 || servo_id > 6) {
    std::cerr << "Error: Invalid servo ID: " << servo_id << std::endl;
    return false;
  }
  ArmSegment& segment = *segments[servo_id - 1];

  Position curr = this->driver.get_current_position();
  const double start = angle_of(curr, servo_id);

  if (!segment.move_to(angle)) return false;

  // The controller occasionally accepts a write without moving the servo. If the servo hasn't
  // moved away from its start angle shortly after the command, send it again.
  // (A claw closing on an object stops short of its target, so "started moving" is the check, not "arrived".)
  if (std::abs(angle - start) > MAX_ERROR) {
    for (int attempt = 0; ; ++attempt) {
      bool moved = false;
      for (int waited = 0; waited < MOVE_START_MS && !moved; waited += AWAIT_POLL_MS) {
        sleep_ms(AWAIT_POLL_MS);
        Position now = this->driver.get_current_position();
        moved = std::abs(angle_of(now, servo_id) - start) > MAX_ERROR;
      }
      if (moved) break;
      if (attempt == MOVE_RETRIES) {
        std::cerr << "Error: servo " << servo_id << " never moved from " << start << " toward " << angle
                  << " after " << MOVE_RETRIES << " resends" << std::endl;
        return false;
      }
      std::cerr << "Warning: servo " << servo_id << " did not move from " << start << " toward " << angle
                << ", resending (resend " << attempt + 1 << ")" << std::endl;
      segment.move_to(angle);
    }
  }

  // The claw may stall on an object, so only the other joints wait to arrive
  if (servo_id != 6) {
    angle_of(curr, servo_id) = angle;
    this->await(curr);
  }
  return true;
}

double RobotArm::read_segment(int servo_id) {
  Position curr = driver.get_current_position();

  switch (servo_id) {
    case 1:
      printf("Current position of servo 1 (waist): %f\n", curr.angle_1);
      return curr.angle_1;
    case 2:
      printf("Current position of servo 2 (shoulder): %f\n", curr.angle_2);
      return curr.angle_2;
    case 3:
      printf("Current position of servo 3 (elbow): %f\n", curr.angle_3);
      return curr.angle_3;
    case 4:
      printf("Current position of servo 4 (wrist pitch): %f\n", curr.angle_4);
      return curr.angle_4;
    case 5:
      printf("Current position of servo 5 (wrist roll): %f\n", curr.angle_5);
      return curr.angle_5;
    case 6:
      printf("Current position of servo 6 (claw): %f\n", curr.angle_6);
      return curr.angle_6;
    default:
      std::cerr << "Error: Invalid servo ID: " << servo_id << std::endl;
      return -1;
  }
}

void RobotArm::close_claw() {
  std::cout << "Closing claw" << std::endl;
  this->claw_closed = true;
  move_segment(6, 140);
}

void RobotArm::open_claw() {
  std::cout << "Opening claw" << std::endl;
  this->claw_closed = false;
  move_segment(6, 30);
}

void RobotArm::toggle_claw() {
  if (this->claw_closed) {
    move_segment(6, 30);
    claw_closed = false;
  }
  else {
    move_segment(6, 140);
    claw_closed = true;
  }
}

void RobotArm::home(bool claw_open) {
  double claw_angle = claw_open ? CLAW_HOME : driver.get_current_position().angle_6;
  move_to(WAIST_HOME, SHOULDER_HOME, ELBOW_HOME, WRIST_HOME, WRIST_ROLL_HOME, claw_angle);
}

void RobotArm::interrupt() {
  this->driver.set_interrupted();
}
