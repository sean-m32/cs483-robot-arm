#pragma once

#include "types.hh"

#define M_TO_IN 39.37
#define MAX_REACH 12.0 // horizontal reach from the base, in inches

#define MAX_ERROR 2.0
#define AWAIT_POLL_MS 25
#define AWAIT_MS 1000

/**
 * @brief Sleeps the thread for milliseconds
 *
 * @param ms Duration (in milliseconds) to sleep for
 */
void sleep_ms(int ms);

/**
 * @brief Converts degrees to radians
 * 
 * @param deg Angle in degrees
 *
 * @returns Angle in radians
 */
double deg_to_rad(double deg);

/**
 * @brief Converts radians to degrees
 *
 * @param rad Angle in radians
 *
 * @returns Angle in degrees
 */
double rad_to_deg(double rad);

/**
 * @brief Transform a point from camera-relative coordinates into arm-relative coordinates
 *
 * @param q The current position of the arm
 * @param cam_point the detected 3D coordinates of the object, relative to the camera
 *
 * @returns Detected 3D coordinates of the object, relative to the arm's base
 */
Point camera_to_arm(const Position& q, Point cam_point);
