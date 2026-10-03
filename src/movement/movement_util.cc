#include <sys/param.h>
#include "movement/movement_util.hh"

double pos_to_angle(int pos) {
  return (pos - POS_MIN) * (ANGLE_MAX - ANGLE_MIN) / (POS_MAX - POS_MIN) + ANGLE_MIN;
}

int angle_to_pos(double angle) {
  angle = MAX(ANGLE_MIN, MIN(ANGLE_MAX, angle));
  return (int)((POS_MAX - POS_MIN) * (angle - ANGLE_MIN) / (ANGLE_MAX - ANGLE_MIN) + POS_MIN);
}