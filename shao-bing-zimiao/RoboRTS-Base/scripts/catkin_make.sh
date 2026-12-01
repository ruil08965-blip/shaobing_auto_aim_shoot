#!/usr/bin/env bash
# Compatibility entry point retained for existing callers; this is a ROS 2 workspace.
set -e
roborts_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd -P)"
printf 'Building RoboRTS with ROS 2 Humble and colcon.\n'
exec bash "$roborts_root/scripts/build_auto_aim.bash" --packages-up-to roborts_base "$@"
