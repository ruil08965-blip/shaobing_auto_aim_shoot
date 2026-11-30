#!/usr/bin/env bash
# Run locally so sudo can ask for the machine password in your own terminal.
set -euo pipefail
export PATH="/usr/bin:/bin:$PATH"
autoaim_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
mkdir -p "$autoaim_root/.local-deps/logs"
autoaim_packages=(
  ros-humble-navigation2 ros-humble-nav2-bringup ros-humble-slam-toolbox
  ros-humble-pcl-ros ros-humble-spatio-temporal-voxel-layer
  ros-humble-behaviortree-cpp ros-humble-joint-state-publisher
  gazebo ros-humble-gazebo-ros-pkgs
  libapr1-dev libaprutil1-dev libprotobuf-dev protobuf-compiler libprotoc-dev
  ros-humble-ackermann-msgs ros-humble-libg2o ros-humble-dwb-critics
  ros-humble-nav-2d-utils ros-humble-ament-cmake-black
)
printf 'Installing system dependencies for this Ubuntu 22.04 / ROS 2 Humble workspace.\n'
sudo -v
sudo apt-get update 2>&1 | tee "$autoaim_root/.local-deps/logs/system-apt-update.log"
sudo apt-get install --no-remove -y "${autoaim_packages[@]}" \
  2>&1 | tee "$autoaim_root/.local-deps/logs/system-apt-install.log"
printf '\nSystem dependency installation finished.\n'
