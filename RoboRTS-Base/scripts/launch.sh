#!/usr/bin/env bash
set -e
roborts_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd -P)"
source "$roborts_root/scripts/env_auto_aim.bash"
exec ros2 launch roborts_base base.launch.py "$@"
