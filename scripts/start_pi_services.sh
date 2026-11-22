#!/bin/bash

PROJECT_DIR="/code/cs483-robot-arm"
export FASTDDS_BUILTIN_TRANSPORTS=UDPv4
source /opt/ros/jazzy/setup.bash
source /code/cs483-robot-arm/ros/install/setup.bash

#this is to clean up anything from a previous run
pkill -9 -u "$USER" -f web_video_server 2>/dev/null
pkill -9 -u "$USER" -f crow_mock 2>/dev/null
pkill -9 -u "$USER" -f crow_arm 2>/dev/null
sleep 1

# When script exits (by me doing Ctrl+C), this stop everything it started
trap 'kill 0' EXIT

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"

ros2 run web_video_server web_video_server --ros-args -p server_threads:=4 &
"$PROJECT_DIR/bin/api" &
ros2 launch rosbridge_server rosbridge_websocket_launch.xml
