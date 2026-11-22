#!/bin/bash

sudo systemctl restart ros_launch_cam ros_launch_depth start_web
ros2 daemon stop
ros2 daemon start
