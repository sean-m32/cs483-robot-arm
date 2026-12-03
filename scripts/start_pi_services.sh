#!/bin/bash

PROJECT_DIR="/code/cs483-robot-arm"
export FASTDDS_BUILTIN_TRANSPORTS=UDPv4
source /opt/ros/jazzy/setup.bash
source $PROJECT_DIR/ros/install/setup.bash

# clean up anything from a previous run
pkill -9 -u "$USER" -f web_video_server 2>/dev/null
pkill -9 -u "$USER" -f crow_mock 2>/dev/null
pkill -9 -u "$USER" -f crow_arm 2>/dev/null

sleep 1

# When script exits (by me doing Ctrl+C), this stop everything it started
trap 'kill 0' EXIT

# Check if website needs to be rebuilt
cd $PROJECT_DIR/web

HASH_FILE=".build-hash"
CURRENT_HASH=$(find src package.json package-lock.json -type f 2>/dev/null | sort | xargs sha256sum | sha256sum | awk '{print $1}')

if [ ! -d "dist" ] || [ ! -f "$HASH_FILE" ] || [ "$(cat "$HASH_FILE")" != "$CURRENT_HASH" ]; then
  echo "Changes detected. Running build..."
  npm run build
  echo "$CURRENT_HASH" > "$HASH_FILE"
else
  echo "Website build is up to date."
fi

# Start ROS nodes and website
ros2 run web_video_server web_video_server --ros-args -p server_threads:=4 &
ros2 launch rosbridge_server rosbridge_websocket_launch.xml &
npm run preview -- --host
