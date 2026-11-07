#pragma once

#include <cstdint>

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

struct Point {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};
