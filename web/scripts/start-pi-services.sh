#!/usr/bin/env bash
# starts the following commands
# 1. export so the rosbridge actually gets the data and doesn't just load forever
# 2. starts the web_video_server first to show the camera in the website
# 3. starts the rosbridge connection

export FASTDDS_BUILTIN_TRANSPORTS=UDPv4
source /opt/ros/jazzy/setup.bash
source /code/cs483-robot-arm/ros/color_shape_detector/install/setup.bash

# When script exits (by me doing Ctrl+C), this stop everything it started
trap 'kill 0' EXIT

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

ros2 run web_video_server web_video_server --ros-args -p server_threads:=4 &
"$SCRIPT_DIR/../mock/crow_mock" &
ros2 launch rosbridge_server rosbridge_websocket_launch.xml