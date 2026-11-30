"""Current navigation and decision entry, replacing obsolete package names."""

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, TimerAction
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    navigation = os.path.join(
        get_package_share_directory('rm_nav_bringup'), 'launch', 'bringup_real.launch.py')
    decision = os.path.join(
        get_package_share_directory('rm_behavior_tree'), 'launch', 'rm_behavior_tree.launch.py')
    return LaunchDescription([
        DeclareLaunchArgument('decision', default_value='true'),
        IncludeLaunchDescription(PythonLaunchDescriptionSource(navigation)),
        TimerAction(period=7.0, actions=[IncludeLaunchDescription(
            PythonLaunchDescriptionSource(decision),
            condition=IfCondition(LaunchConfiguration('decision')))]),
    ])
