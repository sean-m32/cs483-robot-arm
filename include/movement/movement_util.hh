/**
 * @file movement_util.hh
 * @brief Defines arm measurements and arm position conversions
 */

#pragma once

// Hardware limits
#define POS_MIN 900
#define POS_MAX 4000
#define ANGLE_MIN 0
#define ANGLE_MAX 253

// Arm segment lengths (in inches)
#define UPPER_ARM_LENGTH 3.26
#define FOREARM_LENGTH 3.26
#define WRIST_LENGTH 7.26
#define WRIST_PITCH -65

// Camera measurements from center of gripper
#define CAM_ALONG (WRIST_LENGTH - 3)
#define CAM_UP 1.0

/**
 * @brief Converts a "pos" to a servo angle
 *
 * @param pos Position to convert
 *
 * @returns Angle (in degrees) of the pos
 *
 * The servos expect angle data to be formatted as a "pos" (defined by the servo manufacturer).
 * This function converts a "pos" that is read from a servo to an actual angle.
 */
double pos_to_angle(int pos);

/**
 * @brief Converts an angle to a "pos"
 *
 * @param angle Angle (in degrees) to convert to position
 *
 * @returns Pos for the specified angle
 *
 * The servos expect angle data to be formatted as a "pos" (defined by the servo manufacturer).
 * This function converts an angle to a "pos" that can be written to a servo.
 */
int angle_to_pos(double angle);
