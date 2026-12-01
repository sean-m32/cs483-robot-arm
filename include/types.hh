#pragma once

#include <cstdint>

/**
 * @brief Struct that contains all data needed to write to the arm
 */
struct I2CMessage {
  /**
   * @brief Servo ID to move
   */
  uint8_t servo_id;

  /**
   * @brief Angle to move servo to
   */
  double target_angle;

  /**
   * @brief Time in which to move the servo
   */
  double motion_time_ms;
};

/**
 * @brief Struct that contains all 6 angles for the arm position
 */
struct Position {
  /**
   * @brief Waist angle
   */
  double angle_1 = 0.0;

  /**
   * @brief Shoulder angle
   */
  double angle_2 = 0.0;

  /**
   * @brief Elbow angle
   */
  double angle_3 = 0.0;

  /**
   * @brief Wrist angle
   */
  double angle_4 = 0.0;

  /**
   * @brief Wrist pitch angle
   */
  double angle_5 = 0.0;

  /**
   * @brief Claw angle
   */
  double angle_6 = 0.0;
};


/**
 * @brief Struct for a 3D Cartesian point
 */
struct Point {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};
