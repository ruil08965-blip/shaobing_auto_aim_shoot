#!/usr/bin/env bash
set -e
autoaim_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd -- "$autoaim_root"
autoaim_ros_setup="${AUTO_AIM_ROS_SETUP:-/opt/ros/humble/setup.bash}"
if [[ ! -f "$autoaim_ros_setup" ]]; then
  printf 'ROS 2 Humble 环境不存在：%s\n' "$autoaim_ros_setup" >&2
  exit 1
fi
source "$autoaim_ros_setup"
if [[ "${ROS_DISTRO:-}" != humble ]]; then
  printf '此工作区需要 ROS 2 Humble。\n' >&2
  exit 1
fi
# Use Ubuntu's CMake and Python rather than an unrelated virtual environment.
export PATH="/usr/bin:/bin:$PATH"
export CMAKE_BUILD_PARALLEL_LEVEL="${AUTO_AIM_BUILD_JOBS:-2}"
if [[ ! "$CMAKE_BUILD_PARALLEL_LEVEL" =~ ^[1-9][0-9]*$ ]]; then
  printf 'AUTO_AIM_BUILD_JOBS 必须是正整数。\n' >&2
  exit 2
fi
export MAKEFLAGS="-j$CMAKE_BUILD_PARALLEL_LEVEL"

# Preserve copied outputs and use ASCII output paths for Humble's rosidl.
/usr/bin/python3 "$autoaim_root/scripts/workspace_paths.py" prepare
autoaim_build="$(realpath -- "$autoaim_root/build")"
autoaim_install="$(realpath -- "$autoaim_root/install")"

autoaim_prefix="$autoaim_root/.local-deps/install"
autoaim_opencv="${AUTO_AIM_OPENCV_DIR:-/usr/lib/$(gcc -dumpmachine)/cmake/opencv4}"
if [[ ! -f "$autoaim_opencv/OpenCVConfig.cmake" ]]; then
  printf '找不到系统 OpenCV 开发配置：%s\n' "$autoaim_opencv" >&2
  exit 1
fi
if [[ -d "$autoaim_prefix" ]]; then
  export CMAKE_PREFIX_PATH="$autoaim_prefix${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
  export LD_LIBRARY_PATH="$autoaim_prefix/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi
if [[ ! -f "$autoaim_prefix/include/g2o/core/auto_differentiation.h" ]] ||
   [[ ! -f "$autoaim_prefix/share/sophus/cmake/SophusConfig.cmake" ]]; then
  printf '请先准备本项目的固定版本依赖：bash "%s/scripts/setup_auto_aim_deps.bash"\n' "$autoaim_root" >&2
  exit 1
fi

autoaim_base_paths=(JF_vision RoboRTS-Base behavior_tree/rm_decision_interfaces)
case "${AUTO_AIM_BUILD_SCOPE:-auto_aim}" in
  auto_aim) ;;
  all)
    autoaim_base_paths=(JF_vision RoboRTS-Base pb_sentry behavior_tree \
      pb2025_robot_description pb_omni_pid_pursuit_controller \
      .local-deps/src/rmoss_gz_resources .local-deps/src/sdformat_tools)
    if [[ ! -f "$autoaim_prefix/include/livox_lidar_api.h" ]] ||
       [[ ! -d "$autoaim_root/.local-deps/python/xmacro" ]]; then
      printf '请先运行：bash "%s/scripts/setup_workspace_deps.bash"\n' "$autoaim_root" >&2
      exit 1
    fi
    ;;
  *) printf 'AUTO_AIM_BUILD_SCOPE must be auto_aim or all.\n' >&2; exit 2 ;;
esac
if [[ -d "$autoaim_root/.local-deps/python" ]]; then
  export PYTHONPATH="$autoaim_root/.local-deps/python:/usr/lib/python3/dist-packages${PYTHONPATH:+:$PYTHONPATH}"
  export PATH="$autoaim_root/.local-deps/python/bin:$PATH"
fi

colcon build --base-paths "${autoaim_base_paths[@]}" \
  --build-base "$autoaim_build" --install-base "$autoaim_install" \
  --symlink-install --parallel-workers 1 \
  --cmake-args "-DBUILD_TESTING=${AUTO_AIM_BUILD_TESTING:-OFF}" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON -DPython3_EXECUTABLE=/usr/bin/python3 \
  "-DOpenCV_DIR=$autoaim_opencv" "$@"
/usr/bin/python3 "$autoaim_root/scripts/workspace_paths.py" merge
