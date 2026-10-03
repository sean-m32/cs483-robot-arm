#pragma once

#include <cstdint>

#define POS_MIN 900
#define POS_MAX 3100
#define ANGLE_MIN 0
#define ANGLE_MAX 180

struct I2CMessage {
  uint8_t servo_id;
  double target_angle;
  double motion_time_ms;
};

struct Position {
  double angle_1 = 0.0;
  double angle_2 = 0.0;
  double angle_3 = 0.0;
  double angle_4 = 0.0;
  double angle_5 = 0.0;
  double angle_6 = 0.0;
};
