#!/usr/bin/env bash
# The historical Noetic/catkin container does not support the ROS 2 packages here.
set -e
roborts_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd -P)"
printf 'The legacy ROS 1 Docker workflow is disabled for this ROS 2 Humble workspace.\n' >&2
printf 'Build: bash "%s/RoboRTS-Base/scripts/catkin_make.sh"\n' "$roborts_root" >&2
printf 'Launch: bash "%s/RoboRTS-Base/scripts/launch.sh"\n' "$roborts_root" >&2
exit 2
