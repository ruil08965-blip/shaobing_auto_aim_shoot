#!/usr/bin/env bash
# Native, localhost-only acceptance checks; never open real camera/serial devices.
set -e
workspace_root="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd -P)"
cd "$workspace_root"
source scripts/env_auto_aim.bash
export ROS_DOMAIN_ID=182 ROS_LOCALHOST_ONLY=1
# Humble otherwise silently skips every cppcheck 2.x case.
export AMENT_CPPCHECK_ALLOW_SLOW_VERSIONS=1
workspace_paths=(JF_vision RoboRTS-Base pb_sentry behavior_tree
  pb2025_robot_description pb_omni_pid_pursuit_controller
  .local-deps/src/rmoss_gz_resources .local-deps/src/sdformat_tools)
for workspace_test in armor_detector/test_pose_estimator armor_solver/test_small_armor_input \
  livox_ros_driver2/test_imu_queue; do
  if [[ ! -x "build/$workspace_test" ]]; then
    printf 'Build tests first: AUTO_AIM_BUILD_TESTING=ON bash scripts/build_workspace.bash\n' >&2
    exit 1
  fi
done
rosdep check --from-paths "${workspace_paths[@]}" --ignore-src
python3 scripts/test_workspace_environment.py
colcon test --base-paths "${workspace_paths[@]}" --build-base "$(realpath build)" \
  --return-code-on-test-failure
colcon test-result --test-result-base "$(realpath build)" --verbose
python3 scripts/audit_workspace.py
python3 scripts/check_virtual_launch.py
python3 scripts/check_pose_orientation.py
python3 scripts/check_image_preview.py
python3 scripts/check_roborts_protocol.py
python3 scripts/check_teb_examples.py
python3 scripts/check_navigation.py
python3 scripts/check_gazebo.py
printf '\nWorkspace acceptance checks passed. No real hardware was opened.\n'
