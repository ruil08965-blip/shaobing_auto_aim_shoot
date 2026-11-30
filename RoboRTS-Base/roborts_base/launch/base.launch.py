"""ROS 2 entry point for the AA/CRC16/CRC32 RoboRTS driver."""

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    default_config = os.path.join(
        get_package_share_directory('roborts_base'), 'config', 'base.yaml')
    return LaunchDescription([
        DeclareLaunchArgument('params_file', default_value=default_config),
        Node(package='roborts_base', executable='roborts_base_node',
             parameters=[LaunchConfiguration('params_file')], output='screen'),
    ])
