#!/usr/bin/env bash
set -e
export AUTO_AIM_BUILD_SCOPE=all
exec bash "$(dirname -- "${BASH_SOURCE[0]}")/build_auto_aim.bash" "$@"
