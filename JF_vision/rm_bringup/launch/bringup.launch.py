
import os
import sys
import yaml
from ament_index_python.packages import get_package_share_directory
from launch.substitutions import Command
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess, IncludeLaunchDescription, TimerAction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from ament_index_python.packages import get_package_share_directory
sys.path.append(os.path.join(get_package_share_directory('rm_bringup'), 'launch'))


def generate_launch_description():

    from launch_ros.descriptions import ComposableNode
    from launch_ros.actions import ComposableNodeContainer, Node, SetParameter, PushRosNamespace
    from launch.actions import TimerAction, Shutdown
    from launch import LaunchDescription

    launch_params = yaml.safe_load(open(os.path.join(
        get_package_share_directory('rm_bringup'), 'config', 'launch_params.yaml')))

    SetParameter(name='rune',value=launch_params['rune']),
    robot_gimbal_description = Command(['xacro ', os.path.join(
        get_package_share_directory('rm_robot_description'), 'urdf', 'rm_gimbal.urdf.xacro'),
        ' xyz:=', launch_params['odom2camera']['xyz'], ' rpy:=', launch_params['odom2camera']['rpy']])
    
    robot_navigation_description = Command(['xacro ', os.path.join(
        get_package_share_directory('rm_robot_description'), 'urdf', 'sentry.urdf.xacro')])

    robot_gimbal_publisher = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        parameters=[{'robot_description': robot_gimbal_description,
                    'publish_frequency': 1000.0}]
    )
    
    robot_navigation_publisher = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        parameters=[{'robot_description': robot_navigation_description,}]
                    # 'publish_frequency': 1000.0}]
    )

    roborts = Node(
        package='roborts_base',
        executable='roborts_base_node'
    )
    color_arg = DeclareLaunchArgument(
        'color',
        default_value='blue',
        description='选择颜色，red 或 blue'
    )

    color = 'blue'
    # 解析命令行参数（例如 color:=red 或 color:=blue）
    for arg in sys.argv:
        if arg.startswith('color:='):
            color = arg.split(':=')[1]
            break

    # 根据颜色判断需要检查的文件名：red 对应 rad.pcd，blue 对应 blue.pcd
    file_name = 'rad.pcd' if color.lower() == 'red' else 'blue.pcd'

    # 获取 rm_nav_bringup 包的 share 目录，并构造 PCD 文件夹下的文件路径
    rm_nav_share = get_package_share_directory('rm_nav_bringup')
    bt_tree_share = get_package_share_directory('rm_behavior_tree')
    file_path = os.path.join(rm_nav_share, 'PCD', file_name)

    # file_exists = os.path.exists(file_path)
    nav =0

    launch_actions = [color_arg]
    def get_params(name):
        return os.path.join(get_package_share_directory('rm_bringup'), 'config', 'node_params', '{}_params.yaml'.format(name))

    # 图像
    if launch_params['video_play']: 
        image_node  = ComposableNode(
            package='rm_camera_driver',
            plugin='fyt::camera_driver::VideoPlayerNode',
            name='video_player',
            parameters=[get_params('video_player')],
            extra_arguments=[{'use_intra_process_comms': True}]
        )
    else:
         image_node  = ComposableNode(
            package='hik_camera',
            plugin='hik_camera::HikCameraNode',
            name='camera_driver',
            parameters=[get_params('camera_driver')],
            extra_arguments=[{'use_intra_process_comms': True}]
        )


    # 串口
    # if launch_params['virtual_serial']:
    #     serial_driver_node = Node(
    #         package='rm_serial_driver',
    #         executable='virtual_serial_node',
    #         name='virtual_serial',
    #         output='both',
    #         emulate_tty=True,
    #         parameters=[get_params('virtual_serial')],
    #         ros_arguments=['--ros-args', '-p', 'has_rune:=true' if launch_params['rune'] else 'has_rune:=false'],
    #     )
    # else:
    #     serial_driver_node = Node(
    #         package='rm_serial_driver',
    #         executable='rm_serial_driver_node',
    #         name='serial_driver',
    #         output='both',
    #         emulate_tty=True,
    #         parameters=[get_params('serial_driver')],
    #         ros_arguments=['--ros-args', ],
    #     )
        
    # 装甲板识别
    armor_detector_node = ComposableNode(
        package='armor_detector', 
        plugin='fyt::auto_aim::ArmorDetectorNode',
        name='armor_detector',
        parameters=[get_params('armor_detector')],
        extra_arguments=[{'use_intra_process_comms': True}]
    )
    
    # 装甲板解算
    if launch_params['hero_solver']:
        armor_solver_node = Node(
            package='hero_armor_solver',
            executable='hero_armor_solver_node',
            name='armor_solver',
            output='both',
            emulate_tty=True,
            parameters=[get_params('armor_solver')],
            ros_arguments=[],
        )
    else:
        armor_solver_node = Node(
            package='armor_solver',
            executable='armor_solver_node',
            name='armor_solver',
            output='both',
            emulate_tty=True,
            parameters=[get_params('armor_solver')],
            ros_arguments=[],
        )

    # 打符
    rune_detector_node = ComposableNode(    
        package='rune_detector',
        plugin='fyt::rune::RuneDetectorNode',
        name='rune_detector',
        parameters=[get_params('rune_detector')],
        extra_arguments=[{'use_intra_process_comms': True}]
        )
    rune_solver_node = Node(
        package='rune_solver',
        executable='rune_solver_node',
        name='rune_solver',
        output='both',
        emulate_tty=True,
        parameters=[get_params('rune_solver')],
        arguments=['--ros-args',], 
        )

    # 使用intra cmmunication提高图像的传输速度
    def get_camera_detector_container(*detector_nodes):
        nodes_list = list(detector_nodes)
        nodes_list.append(image_node)
        container = ComposableNodeContainer(
            name='camera_detector_container',
            namespace='',
            package='rclcpp_components',
            executable='component_container_mt',
            composable_node_descriptions=nodes_list,
            output='both',
            emulate_tty=True,
            ros_arguments=['--ros-args', ],
        )
        return TimerAction(
            period=2.0,
            actions=[container],
        )

    # 延迟启动
    # delay_serial_node = TimerAction(
    #     period=1.5,
    #     actions=[serial_driver_node],
    # )

    delay_armor_solver_node = TimerAction(
        period=2.0,
        actions=[armor_solver_node],
    )
    
    delay_rune_solver_node = TimerAction(
        period=2.0,
        actions=[rune_solver_node],
    )
    
    if launch_params['rune']:
        cam_detector_node = get_camera_detector_container(armor_detector_node, rune_detector_node)
    else:
        cam_detector_node = get_camera_detector_container(armor_detector_node)

    delay_cam_detector_node = TimerAction(
        period=2.0,
        actions=[cam_detector_node],
        ) 
    
    push_namespace = PushRosNamespace(launch_params['namespace'])
    
    if nav:
        # 如果对应的 PCD 文件存在，则进入导航模式 launch
        launch_actions.append(
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(
                    os.path.join(rm_nav_share, 'launch', 'bringup_real.launch.py')
                ),
                launch_arguments={
                    'world': 'RMUL2026',       
                    'mode': 'nav',
                    'lio': 'pointlio',
                    'localization': 'amcl',
                    'lio_rviz': 'False',
                    'nav_rviz': 'False'
                }.items()
            )
        )
    else:
        # 如果对应的 PCD 文件不存在，则进入 mapping 模式 launch
        launch_actions.append(
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(
                    os.path.join(rm_nav_share, 'launch', 'bringup_real.launch.py')
                ),
                launch_arguments={
                    'world': 'RMUL',
                    'mode': 'mapping',
                    'lio': 'fastlio',
                    'lio_rviz': 'False',
                    'nav_rviz': 'True'
                }.items()
            )
        )
        # 定义保存地图文件的目标目录（rm_nav_bringup 包内的 map 文件夹）
        # target_map_dir = os.path.join(rm_nav_share, 'map')
        # # 构造 bash 命令：依次调用保存 pgm、posegraph 以及 pcd 的服务，并复制生成的文件到目标目录
        # source_dir = '/home/vr/rm_source/pb_rmsimulation/'  # 获取当前工作目录
        # save_command = (
        #     # f"while true; do "
        #     # f"ros2 service call /map_save std_srvs/srv/Trigger; "
        #     # f"ros2 service call /slam_toolbox/save_map slam_toolbox/srv/SaveMap \"{{name: {{data: '{color}'}}}}\"; "
        #     # f"ros2 service call /slam_toolbox/serialize_map slam_toolbox/srv/SerializePoseGraph \"{{filename: '{color}'}}\"; "
        #     # f"cp -f {source_dir}/{color}.pgm {target_map_dir}; "
        #     # f"cp -f {source_dir}/{color}.posegraph {target_map_dir}; "
        #     # f"cp -f {source_dir}/*.pcd {target_map_dir}; "
        #     # f"sleep 60; "
        #     # f"done"
        #     f"ros2 bag record -a -o /home/ubuntu4/rm_ws/rad"
        # )


        # 使用 TimerAction 延迟 60 秒后启动定时任务
        # launch_actions.append(
        #     TimerAction(
        #         period=10.0,
        #         actions=[
        #             ExecuteProcess(
        #                 cmd=['bash', '-c', save_command],
        #                 output='screen'
        #             )
        #         ]
        #     )
        # )
    bt_tree = IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                os.path.join(bt_tree_share, 'launch', 'rm_behavior_tree.launch.py')
            ),
            launch_arguments={
            }.items()
        )
    launch_description_list = [
        robot_gimbal_publisher,
        push_namespace,
        # delay_serial_node,
        delay_cam_detector_node,
        delay_armor_solver_node,
        roborts,
        bt_tree
        ]
    launch_description_list.extend(launch_actions)
    if launch_params['rune']:
        launch_description_list.append(delay_rune_solver_node)
    
    if launch_params['navigation']:
        launch_description_list.append(robot_navigation_publisher)
    
    return LaunchDescription(launch_description_list)