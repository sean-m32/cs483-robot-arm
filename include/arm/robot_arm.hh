/**
 * @file robot_arm.hh
 * @brief Declares the RobotArm class
 */

#pragma once

#include <cmath>

#include "types.hh"
#include "i2c_driver.hh"
#include "arm_segment.hh"
#include "movement/movement_util.hh"
#include "util.hh"

#define WAIST_HOME 90
#define SHOULDER_HOME 35
#define ELBOW_HOME 195
#define WRIST_HOME 180
#define WRIST_ROLL_HOME 45
#define CLAW_HOME 40

/**
 * @brief Class declaration for the robot arm
 * Implementation mainly uses motion_plan function to move to a 3D point in space.
 *
 */
class RobotArm {
 public:
  /**
   * @brief Constructs a new RobotArm object
   * @param i2c_driver an I2CDriver object for sending/receiving data to/from the arm
   */
  RobotArm(I2CDriver& i2c_driver)
    : driver(i2c_driver),
      waist(driver, 1, WAIST_ANGLE_MIN, WAIST_ANGLE_MAX),
      shoulder(driver, 2, SHOULDER_ANGLE_MIN, SHOULDER_ANGLE_MAX),
      elbow(driver, 3, ELBOW_ANGLE_MIN, ELBOW_ANGLE_MAX),
      wrist_pitch(driver, 4, WRIST_PITCH_ANGLE_MIN, WRIST_PITCH_ANGLE_MAX),
      wrist_roll(driver, 5, WRIST_ROLL_ANGLE_MIN, WRIST_ROLL_ANGLE_MAX),
      claw(driver, 6, CLAW_ANGLE_MIN, CLAW_ANGLE_MAX),
      claw_closed(false) {
    move_segment(6, 30);
  } 

  /**
   * @brief Moves the arm to a specified 3D position
   * @returns If the motion was successful
   */
  bool motion_plan(double x, double y, double z);

  /**
   * @brief Overload for motion_plan using the Point struct
   * @returns If the motion was successful
   */
  bool motion_plan(Point target);

  /**
   * @brief Moves arm servos to each specified angle
   *
   * @param waist_angle Angle to move waist servo
   * @param shoulder_angle Angle to move shoulder servo
   * @param elbow_angle Angle to move elbow servo
   * @param wrist_pitch_angle Angle to move the wrist servo
   * @param wrist_roll_angle Angle to roll the wrist servo
   * @param claw_angle Angle to move the claw servo
   *
   * @returns If the motion was successful
   */
  bool move_to(
      double waist_angle,
      double shoulder_angle,
      double elbow_angle,
      double wrist_pitch_angle,
      double wrist_roll_angle,
      double claw_angle
  );

  /**
   * @brief Sleeps until each servo is within MAX_ERROR degrees of the target position
   * @param target Target set of angles to wait for the servo to reach
   */
  void await(Position target);

  /**
   * @brief Moves one individual segment of the arm
   * 
   * @param servo_id Which servo to move
   * @param angle What angle to move the servo to
   *
   * @returns If the motion was successful
   */
  bool move_segment(int servo_id, double angle);

  /**
   * @brief Get the current set of servo angles
   *
   * @returns Position struct of current angles
   */
  Position read_current_angles();

  /**
   * @brief Gets the current angle for one specified servo
   *
   * @param servo_id Which servo to read
   *
   * @returns Angle of the specified servo
   */
  double read_segment(int servo_id);

  /**
   * @brief Returns the arm to the home position
   *
   * @param claw_open Whether or not to open the claw during the motion
   */
  void home(bool claw_open = true);

  /**
   * @brief Toggles the current state of the claw
   */
  void toggle_claw();

  /**
   * @brief Sets the current state of the claw to open
   */
  void close_claw();

  /**
   * @brief Sets the current state of the claw to closed
   */
  void open_claw();

  /**
   * @brief Interrupts the claw for emergency-stop or program shutdown/cleanup
   */
  void interrupt();

 private:
  /**
   * @brief i2c driver for arm communications
   */
  I2CDriver& driver;

  /**
   * @brief Waist arm segment
   */
  ArmSegment waist;

  /**
   * @brief Shoulder arm segment
   */
  ArmSegment shoulder;

  /**
   * @brief Elbow arm segment
   */
  ArmSegment elbow;

  /**
   * @brief Wrist arm segment
   */
  ArmSegment wrist_pitch;

  /**
   * @brief Wrist roll arm segment
   */
  ArmSegment wrist_roll;

  /**
   * @brief Claw arm segment
   */
  ArmSegment claw;

  /**
   * @brief Current state of the claw
   */
  bool claw_closed;
};
