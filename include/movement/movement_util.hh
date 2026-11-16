#pragma once

#define POS_MIN 900
#define POS_MAX 3100
#define ANGLE_MIN 0
#define ANGLE_MAX 180

// Arm segment lengths (in inches)
#define UPPER_ARM_LENGTH 3.26
#define FOREARM_LENGTH 3.26
#define WRIST_LENGTH 7.26
#define WRIST_PITCH -65

#define CAM_ALONG (WRIST_LENGTH - 3)
#define CAM_UP 1.0

double pos_to_angle(int pos);
int angle_to_pos(double angle);
