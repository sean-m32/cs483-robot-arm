#pragma once

#include "types.hh"

#define M_TO_IN 39.37
#define MAX_REACH 12.0 // horizontal reach from the base, in inches

void sleep_ms(int ms);

double deg_to_rad(double deg);

double rad_to_deg(double rad);

// Transform a point from the camera optical frame (meters; x right, y down, z forward)
// into arm coordinates (inches; origin at the shoulder, y up), using the pose the arm was in 
// when the frame was captured.
Point camera_to_arm(const Position& q, Point cam_point);
