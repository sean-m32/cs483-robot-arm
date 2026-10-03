#include <time.h>
#include <sys/param.h>
#include "util.hh"
#include <cmath>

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
double pos_to_angle(int pos) {
  return (pos - POS_MIN) * (ANGLE_MAX - ANGLE_MIN) / (POS_MAX - POS_MIN) + ANGLE_MIN;
}

int angle_to_pos(double angle) {
  angle = MAX(ANGLE_MIN, MIN(ANGLE_MAX, angle));
  return (int)((POS_MAX - POS_MIN) * (angle - ANGLE_MIN) / (ANGLE_MAX - ANGLE_MIN) + POS_MIN);
}
