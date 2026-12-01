# The old Noetic/Focal container cannot build the ROS 2 packages in this tree.
# Use RoboRTS-Base/scripts/catkin_make.sh and scripts/launch.sh on Ubuntu 22.04.
ARG BASE_IMAGE=ros:humble-ros-base-jammy
FROM ${BASE_IMAGE}
RUN printf 'Legacy RoboRTS Docker workflow is disabled; use the native ROS 2 Humble scripts.\n' >&2; exit 2
