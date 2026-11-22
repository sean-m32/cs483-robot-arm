#pragma once

/* Hardware limits */
#define POS_MIN 900
#define POS_MAX 4000
#define ANGLE_MIN 0
#define ANGLE_MAX 253 // 180 for 3100 as a max range

// Arm segment lengths (in inches)
#define UPPER_ARM_LENGTH 3.26
#define FOREARM_LENGTH 3.26
#define WRIST_LENGTH 7.26
#define WRIST_PITCH -65

#define CAM_ALONG (WRIST_LENGTH - 3)
#define CAM_UP 1.0

double pos_to_angle(int pos);
int angle_to_pos(double angle);
