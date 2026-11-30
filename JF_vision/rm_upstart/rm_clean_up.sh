#!/bin/bash

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
HOME_DIR="${HOME:-$(getent passwd "$(id -u)" | cut -d: -f6)}"
WORKING_DIR="$(cd -- "${RM_WORKSPACE_DIR:-$SCRIPT_DIR/../..}" && pwd)" || exit 1
export ROS_HOSTNAME="$(hostname)"
export ROS_HOME="${ROS_HOME:-$HOME_DIR/.ros}"
if [[ ! -f "$WORKING_DIR/scripts/env_auto_aim.bash" ]]; then
    echo "Missing workspace environment: $WORKING_DIR/scripts/env_auto_aim.bash" >&2
    exit 1
fi
source "$WORKING_DIR/scripts/env_auto_aim.bash" || exit 1
pkill rm_watch_dog.sh # 杀掉看门狗
pkill -f ros  # 杀掉所有ROS2进程
ros2 daemon stop
ros2 daemon start
sleep 1
