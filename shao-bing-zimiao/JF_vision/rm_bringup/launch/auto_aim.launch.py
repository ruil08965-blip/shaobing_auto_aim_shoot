"""Standalone armor auto-aim, without navigation or behavior tree packages."""

import atexit
import errno
import os
import shlex
import socket

import yaml
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, OpaqueFunction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.conditions import IfCondition, UnlessCondition
from launch.substitutions import Command, FindExecutable, LaunchConfiguration
from launch_ros.actions import ComposableNodeContainer, LoadComposableNodes, Node
from launch_ros.descriptions import ComposableNode, ParameterValue


_INSTANCE_LOCK_KEY = 'auto_aim_instance_socket'


def _acquire_instance(context):
    """Keep the globally named nodes unique for this user and ROS domain."""
    raw_domain = context.environment.get('ROS_DOMAIN_ID', '0')
    try:
        domain = int(raw_domain)
    except ValueError as error:
        raise RuntimeError('ROS_DOMAIN_ID must be an integer, got {!r}'.format(raw_domain)) from error
    # Abstract UNIX sockets disappear when their last descriptor closes. Python
    # sockets are close-on-exec, so launched ROS nodes cannot retain this lock.
    guard = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    try:
        guard.bind('\0shao-bing-zimiao:auto-aim:{}:{}'.format(os.getuid(), domain))
    except OSError as error:
        guard.close()
        if error.errno == errno.EADDRINUSE:
            raise RuntimeError(
                'auto_aim.launch.py is already running for this user in ROS_DOMAIN_ID={}. '
                'Close the original launch with Ctrl+C before restarting it; '
                'a separate ROS_DOMAIN_ID is required for a parallel test.'.format(domain)
            ) from error
        raise
    # Globals are exposed through context.locals and survive nested launch scopes.
    context.extend_globals({_INSTANCE_LOCK_KEY: guard})
    # OnShutdown begins asynchronous node teardown. Hold the lock until this
    # launch process exits, including while its child nodes are still stopping.
    atexit.register(guard.close)
    return []


def generate_launch_description():
    bringup = get_package_share_directory('rm_bringup')
    description = get_package_share_directory('rm_robot_description')
    with open(os.path.join(bringup, 'config', 'launch_params.yaml')) as stream:
        config = yaml.safe_load(stream)

    def params(name):
        return os.path.join(bringup, 'config', 'node_params', name + '_params.yaml')

    virtual = LaunchConfiguration('virtual_serial')
    camera = LaunchConfiguration('camera')
    # Separate containers allow detector startup without a physical camera.
    robot_description = ParameterValue(Command([
        FindExecutable(name='xacro'), ' ',
        shlex.quote(os.path.join(description, 'urdf', 'auto_aim.urdf.xacro')),
        ' xyz:="', config['odom2camera']['xyz'].strip('"'), '"',
        ' rpy:="', config['odom2camera']['rpy'].strip('"'), '"',
    ]), value_type=str)

    return LaunchDescription([
        DeclareLaunchArgument('virtual_serial', default_value='true',
                              description='Use simulated gimbal feedback'),
        DeclareLaunchArgument('camera', default_value='true',
                              description='Start the physical Hikvision camera'),
        DeclareLaunchArgument('roborts_params', default_value=os.path.join(
            get_package_share_directory('roborts_base'), 'config', 'base.yaml'),
            description='ROS 2 parameters for the real RoboRTS serial driver'),
        # Execute only when launching; argument inspection never acquires a lock.
        OpaqueFunction(function=_acquire_instance),
        Node(package='robot_state_publisher', executable='robot_state_publisher',
             parameters=[{'robot_description': robot_description}], output='screen'),
        Node(package='rm_serial_driver', executable='virtual_serial_node',
             name='serial_driver', condition=IfCondition(virtual),
             parameters=[params('virtual_serial'),
                         {'has_rune': False, 'child_frame': 'aim_link'}], output='screen'),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(os.path.join(
                get_package_share_directory('roborts_base'), 'launch', 'base.launch.py')),
            condition=UnlessCondition(virtual),
            launch_arguments={'params_file': LaunchConfiguration('roborts_params')}.items()),
        ComposableNodeContainer(
            name='vision_container', namespace='',
            package='rclcpp_components', executable='component_container_mt',
            composable_node_descriptions=[ComposableNode(
                package='armor_detector', plugin='fyt::auto_aim::ArmorDetectorNode',
                name='armor_detector', parameters=[params('armor_detector')],
                extra_arguments=[{'use_intra_process_comms': True}])],
            output='screen'),
        Node(package='armor_solver', executable='armor_solver_node', name='armor_solver',
             parameters=[params('armor_solver')], output='screen'),
        LoadComposableNodes(
            target_container='vision_container', condition=IfCondition(camera),
            composable_node_descriptions=[ComposableNode(
                package='hik_camera', plugin='hik_camera::HikCameraNode',
                name='camera_driver', parameters=[params('camera_driver')],
                extra_arguments=[{'use_intra_process_comms': True}])]),
    ])
