# JF_vision 自瞄系统 ROS 集成层与配置分析

## 1. 节点拓扑

| 节点 | 订阅 | 发布 / 服务 |
|---|---|---|
| `robot_state_publisher`（rm_gimbal.urdf.xacro，bringup.launch.py:27） | — | TF `odom→aim_link`(floating)、`camera_link→camera_optical_frame`；1 kHz |
| `camera_driver`=hik_camera（ComposableNode） | — | `image_raw`(rgb8, sensor QoS)+`camera_info`，frame_id=`camera_optical_frame`（hik_camera_node.cpp:45,74,87,95） |
| `armor_detector`（ComposableNode, intra-process） | `image_raw`、`camera_info`（均 SensorDataQoS，node.cpp:114,126） | `armor_detector/armors`(SensorDataQoS:69)、`armor_detector/marker`(10)、debug_lights/debug_armors(10)、binary/number/result_img（image_transport）；srv `armor_detector/set_mode`(:143) |
| `armor_solver`（独立 Node，非组件） | `armor_detector/armors`，经 `tf2_ros::MessageFilter`（`rmw_qos_profile_sensor_data`，node.cpp:121-132） | `armor_solver/target`、`armor_solver/cmd_gimbal`、`armor_solver/measurement`（SensorDataQoS:135-142）、`armor_solver/marker`；srv `armor_solver/set_mode`；250 Hz 定时器(:144) |
| `rm_serial_driver` | `armor_solver/cmd_gimbal`、`rune_solver/cmd_gimbal`（SensorDataQoS，infantry_protocol.cpp:50-57）；srv client 4 个 set_mode(:62-70) | `serial/receive`；TF `odom→aim_link`、`odom→odom_rectify`（serial_driver_node.cpp:112-133，stamp=now+0.006） |

`<node>/heartbeat`(Int64) 由各节点发布（rm_utils/src/heartbeat.cpp:27-28）。

```mermaid
flowchart LR
  CAM[hik_camera]-->|image_raw/camera_info|DET[armor_detector]
  SER[rm_serial_driver]-.->|TF odom→camera_optical_frame|DET
  DET-->|armor_detector/armors|SOL[armor_solver]
  SER-.->|TF odom→aim_link|DET
  SOL-->|cmd_gimbal|SER
```

## 2. 话题与消息

- `Armor.msg`：number/type/distance_to_image_center/`Pose pose`；`Armors.msg`：header+Armor[]。
- `Target.msg`：tracking/id/armors_num/position/velocity/yaw/v_yaw/radius_1/2/d_za/d_zc/yaw_diff/position_diff；`GimbalCmd.msg`：pitch/yaw/yaw_diff/pitch_diff/distance/fire_advice；`Measurement.msg`：x/y/z/yaw；`SetMode.srv`：mode（0 红/1 蓝…，与 `VisionMode`、`EnemyColor{RED=0,BLUE=1}` 一致，common.hpp:23-49）。
- frame_id：图像与 `Armors.header` = `camera_optical_frame`（node.cpp:177 直接沿用图像头）；`Target.header.frame_id=odom`（armor_solver_node.cpp:373）；`GimbalCmd.header` **未赋值**（:174 起只填数值）。
- TF 需求：detector 每帧查 `odom→camera_optical_frame`（node.cpp:156，容差仅 10 ms）；solver 的 MessageFilter 需要 `odom→Armors.header.frame_id`（:123-129）；轨迹 marker 写死 `aim_link`（:501）。

## 3. 参数清单（关键度★）

**armor_detector_params.yaml**（全部能被读取）：`debug:true`(:3)★性能；`target_frame:odom`(:4)；`detect_color:0`=红(:5)；`binary_thres:90`(:6，默认 160)★；`use_pca/use_ba`(:8-9)；`light.*`(:11-14)，其中 **`light.min_ratio:0.0001`（默认 0.08）等于关闭该过滤，疑调试残留**★；`armor.*`(:15-20，`max_large_center_distance:8.0` 默认 5.0)；`classifier_threshold:0.7`(:22)★；`ignore_classes`(:23)。

**armor_solver_params.yaml**：`debug:true`(:3)★；`tracker.tracking_thres:2`(:23，默认 5)★、`lost_time_thres:1.0`(:24，默认 0.3)★；`ekf.sigma2_q_*`(:8-12)、`ekf.r_*`(:14-17)★滤波关键；`solver.max_tracking_v_yaw:60.0`(:29，默认 6.0)★；`solver.bullet_speed:25.0`(:31)★、`gravity:10.0`(:33)★、`resistance:0.092`(:34)★、`iteration_times:20`(:35)。
**未被代码读取**：`max_armor_distance:10.0`(:5，全仓库无声明)、`compenstator_type`(:32，代码声明的是 `compensator_type`，armor_solver.cpp:40)、`pitch_offset`(:37-47，代码声明 `solver.angle_offset`，armor_solver.cpp:49 → 整张补偿表失效)。
**代码声明但 yaml 缺失**：`ekf.sigma2_q_d_zc`（node.cpp:59，回落默认 800，与其它 q≈0.05 差 4 个数量级）★、`solver.shooting_range_width/height`、`min_switching_v_yaw`、`filter.alpha`。

## 4. 相机标定

`rm_bringup/config/camera_info.yaml` **存在**（26 行，由 `camera_driver_params.yaml:3` 以 `package://` 引用，覆盖节点默认的 `hik_camera/config/camera_info.yaml`）。问题：两份文件对同一 1440×1080 **内参严重不一致**（fx 2539.07 vs 1774.22），生效的是 rm_bringup 那份；且该文件自相矛盾：K 的 fx=2539.07/fy=2536.80，而 P 的 fx=2505.23/fy=2516.46（plumb_bob 下应相等，:7-9 vs :24-26），cx=766.57 偏离图像中心 46 px（hik 那份 cx=740 居中）→ 疑为别的镜头/分辨率标定后手改。detector 只用 `k[2],k[5]` 画中心（node.cpp:117），PnP 用整份 CameraInfo；URL 无效时只 WARN（hik_camera_node.cpp:59-63）→ 无内参则 `armor_pose_estimator_` 为空、只发空 armors（node.cpp:181-191）。

## 5. 启动流程

单一 `bringup.launch.py`，无 include 自瞄 launch。顺序靠 `TimerAction` 硬等：串口 1.5 s(:159)、相机+detector 容器 2.0 s(:153) 又被外层 TimerAction 2.0 s 包一层(:179) → **实际 4 s**；solver 2.0 s(:164) 与容器同刻启动（不是等 detector 之后，靠 solver 懒初始化规避）；`PushRosNamespace('')`(:184)。`bringup_navigation.launch.py` 只拉激光/导航栈，与本链路无依赖。

## 6. 可疑问题（按严重度）

1. **自瞄强依赖串口 TF**：detector 查不到 `odom→camera_optical_frame` 就整帧 `return`，连 `armors` 都不发（node.cpp:154-171）；而该 TF 只由串口收包广播（serial_driver_node.cpp:107-117），且**虚拟串口分支被注释**（bringup.launch.py:69-79）→ `launch_params.virtual_serial:true`(:11) 是死参数，永远启动真实串口，无下位机时自瞄完全无输出。
2. **`SetParameter(name='rune',…)` 被丢弃**（bringup.launch.py:19，未加入 LaunchDescription）→ `rune` 参数从未下发；`robotrts` 构造后未注册(:41-44,192)。
3. **参数名错位**：见第 3 节 `pitch_offset`/`compenstator_type`/`max_armor_distance`/`sigma2_q_d_zc`。
4. **`debug` 反复切换会抛异常**：`createDebugPublishers()` 内 `declare_parameter`（node.cpp:393-394），而回调在 false→true 时再次调用(:108-112) → `ParameterAlreadyDeclaredException`；且 `debug:true` 常开 3 路图像+marker，比赛开销大。
5. **死代码/刷屏**：`another_target_` 仅在从未被订阅的 `TargetCallback` 赋值（`target_sub_` 创建被注释，node.cpp:117-119,309-339），但 timerCallback:226-228 每周期走该分支并 `std::cout` 刷屏（250 Hz）。
6. **`GimbalCmd.header` 恒为零**（:174-253）；无目标分支(:229-235)不像 :177-187 那样调用 `set_interrupted()`，补偿器状态可能残留。
7. **TF 双发布风险**：URDF 用 floating joint 定义 `odom→aim_link`（rm_gimbal.urdf.xacro:13），robot_state_publisher 以 1000 Hz 发布（bringup.launch.py:31），与串口广播同名父子变换（serial_driver_node.cpp:114-117）→ 可能 TF_REPEATED_DATA/取到错误姿态，需实车确认。
8. **原作者绝对路径残留：无 `/home/ubuntu4/`**（全仓库 grep 为 0，仅在 build/log 里出现发行版名 "ubuntu"）；实际残留是 `/home/zcf`（FYT 原作者）：`video_player_params.yaml:4`（`/home/zcf/csurm/…/red.avi`）、`armor_detector_node.cpp:186` 注释、`rm_utils/README.md:102`。另 `rm_upstart/rm_watch_dog.sh:9` 用 `$HOME/JF_ws`，与本机目录 `JF_vision` 不符。
9. **仓库不完整**：`rune_detector`、`rune_solver`、`hero_armor_solver`、`rm_camera_driver`(video_play)、`roborts_base` 均不存在（bringup.launch.py:101,122,42 引用）→ 一旦 `video_play/hero_solver/rune` 置 true 立即启动失败；当前 `launch_params.yaml:9-17` 全 false 才可运行。`install/`、`build/` 只构建了 `hik_camera`，其余包未在本机编译。
10. 轻微：detector 与相机 QoS 匹配（`use_sensor_data_qos` 代码默认 true，hik_camera_node.cpp:45；但 hik_camera.launch.py:21 默认 false，两入口不一致）；debug 图像发布器 topic 名与 `armor_detector.result_img.jpeg_quality` 这类声明名(:393)风格不统一且无人消费；串口恒订阅 `rune_solver/cmd_gimbal` 与 4 个 set_mode 服务，`rune:false` 时长期等不到服务端。
