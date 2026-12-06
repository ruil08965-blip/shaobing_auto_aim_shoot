import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node


def generate_launch_description():
    bt_config_dir = os.path.join(get_package_share_directory('rm_behavior_tree'), 'config')

    style = LaunchConfiguration('style')
    use_sim_time = LaunchConfiguration('use_sim_time')

    bt_xml_path = PathJoinSubstitution([bt_config_dir, style])

    rm_behavior_tree_node = Node(
        package='rm_behavior_tree',
        executable='rm_behavior_tree',
        respawn=True,
        respawn_delay=3,
        parameters=[
            {
                'style': bt_xml_path,
                'use_sim_time': use_sim_time,
            }
        ]
    )

    return LaunchDescription([
        DeclareLaunchArgument(
            'style',
            default_value='RMUL_2026.xml',
            description='Behavior tree XML filename in the package config directory',
        ),
        DeclareLaunchArgument('use_sim_time', default_value='False'),
        rm_behavior_tree_node,
    ])
