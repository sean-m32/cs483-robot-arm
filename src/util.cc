#include <time.h>
#include <sys/param.h>
#include "util.hh"
#include <cmath>
#include "movement/movement_util.hh"

void sleep_ms(int ms) {
  struct timespec ts;
  ts.tv_sec = ms / 1000;
  ts.tv_nsec = (ms % 1000) * 1000000;
  nanosleep(&ts, NULL);
}

double deg_to_rad(double deg) {
  return deg * (acos(-1.0) / 180.0);
}

double rad_to_deg(double rad) {
  return rad * (180.0 / acos(-1.0));
}

Point camera_to_arm(const Position& q, Point cam_point) {
  Point obj_point;

  // Forward kinematics in the arm's vertical plane (r = horizontal out, h = up), inverted from motion_planning
  double a1 = deg_to_rad(180 - q.angle_2);       // upper arm
  double a2 = a1 + deg_to_rad(90 - q.angle_3);   // forearm
  double p  = a2 + deg_to_rad(90 - q.angle_4);   // claw / optical axis
  double ur = cos(p),  uh = sin(p);              // along the claw
  double nr = -sin(p), nh = cos(p);              // "top" of the claw (= image up)
  double r_cam = UPPER_ARM_LENGTH * cos(a1) + FOREARM_LENGTH * cos(a2) + CAM_ALONG * ur + CAM_UP * nr;
  double h_cam = UPPER_ARM_LENGTH * sin(a1) + FOREARM_LENGTH * sin(a2) + CAM_ALONG * uh + CAM_UP * nh;

  cam_point.x *= M_TO_IN;
  cam_point.y *= M_TO_IN;
  cam_point.z *= M_TO_IN;
  double r   = r_cam + cam_point.z * ur - cam_point.y * nr;        // z_cam along the claw, y_cam = -top
  double h   = h_cam + cam_point.z * uh - cam_point.y * nh;
  double lat = cam_point.x;                               // right of the arm's plane; flip if the arm reaches the mirror side

  // Rotate out of the arm plane by the waist (inverse of phi4 = 180 - atan2(x, z))
  double psi = deg_to_rad(180 - q.angle_1);
  
  obj_point.x = r * sin(psi) + lat * cos(psi);
  obj_point.z = r * cos(psi) - lat * sin(psi);
  obj_point.y = h;
  return obj_point;
}
