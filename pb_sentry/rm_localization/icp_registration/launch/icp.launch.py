import os
from ament_index_python.packages import get_package_share_directory
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    from launch_ros.actions import Node
    from launch import LaunchDescription

    params = os.path.join(get_package_share_directory('icp_registration'), 'config', 'icp.yaml')
    node = Node(
        package='icp_registration',
        executable='icp_registration_node',
        output='screen',
        parameters=[params, {'pcd_path': LaunchConfiguration('pcd_path')}]
    )

    return LaunchDescription([
        DeclareLaunchArgument('pcd_path', description='Full path to an existing PCD map'),
        node,
    ])
