#pragma once

#define POS_MIN 900
#define POS_MAX 3100
#define ANGLE_MIN 25
#define ANGLE_MAX 100

// Arm segment lengths (in inches)
#define UPPER_ARM_LENGTH 3.5
#define FOREARM_LENGTH 3.5
#define WRIST_LENGTH 7.5
#define WRIST_PITCH -65

double pos_to_angle(int pos);
int angle_to_pos(double angle);