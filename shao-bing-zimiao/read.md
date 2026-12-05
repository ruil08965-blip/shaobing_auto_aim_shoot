# 运行手册

本手册只保留实际启动命令：开自瞄、开相机、开全部功能，以及每个终端写什么。

<a id="terminal"></a>
## 0. 每个新终端先做（两行）

```bash
cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao"
source scripts/env_auto_aim.bash
```

后面每个终端的命令都默认已经执行过这两行。不要用 `bash scripts/env_auto_aim.bash`，要用 `source`。

<a id="build"></a>
## 1. 什么时候需要编译

只有改了 C++、消息、CMake 或移动了目录才需要编译；只改 YAML 参数不用编译。

```bash
cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao"
source scripts/env_auto_aim.bash

# 只编译自瞄相关的 12 个包
bash scripts/build_auto_aim.bash

# 全部功能（导航、行为树等）一起编译
bash scripts/build_workspace.bash
```

编译完成后重新 `source scripts/env_auto_aim.bash`，再启动节点。

<a id="camera-auto-aim"></a>
<a id="auto-aim"></a>
## 2. 开自瞄（3 个终端）

设备：海康相机；不接真实下位机也可以（默认虚拟云台）。开始前停掉其他自瞄、其他相机进程。

| 终端 | 写什么 |
| --- | --- |A | `ros2 launch rm_bringup auto_aim.launch.py` |
| B | `python3 scripts/view_image.py /image_raw` |
| C | `python3 scripts/view_image.py /armor_detector/result_img` |

- 终端 A 启动相机、检测器、解算器、虚拟云台和模型；保持运行。
- 终端 B 看原图；终端 C 看识别结果（绿框=实际送 PnP 的四角，灰框=同帧原始检测，供对照）。
- 终端 A 出现 `Set mode to AUTO_AIM_BLUE` 属正常提示。

验证识别/角点是否抖动时，**相机必须固定**（桌面、三脚架或装回云台）；手持相机晃动属于真实画面运动，滤波不会也不应抵消它。

预览默认只画**绿框**（滤波后、实际送 PnP 的四角）；灰框是"同帧原始检测"对照，仅用于诊断、本身必然抖，默认关闭。要看原始框对比时把 `stabilization.show_raw_corners` 设为 `true`。

<a id="serial"></a>
### 2.1 接真实下位机（云台）

只替换终端 A 的命令（这个入口已经包含 RoboRTS，不要再单独启动 `roborts_base`）：

```bash
ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false
```

真实模式下切换颜色用服务，不用虚拟节点参数：

```bash
ros2 service call /armor_detector/set_mode rm_interfaces/srv/SetMode "{mode: 0}"
ros2 service call /armor_solver/set_mode rm_interfaces/srv/SetMode "{mode: 0}"
```

`0=红，1=蓝`，两条保持一致。查看真实姿态反馈：`ros2 topic echo /recive_angle_ --once`。

<a id="camera"></a>
## 3. 只开相机（2 个终端）

| 终端 | 写什么 |
| --- | --- |
| A | `ros2 run hik_camera hik_camera_node --ros-args -r __node:=camera_driver --params-file JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml -p use_sensor_data_qos:=true` |
| B | `python3 scripts/view_image.py /image_raw` |

开自瞄时不要再单独开相机（自瞄入口已经包含相机）。

<a id="color"></a>
## 4. 颜色、曝光、增益

虚拟云台模式切红/蓝：

```bash
ros2 param set /serial_driver vision_mode 0   # 红
ros2 param set /serial_driver vision_mode 1   # 蓝（默认）
```

在线调曝光/增益：

```bash
ros2 param set /camera_driver exposure_time 1500.0
ros2 param set /camera_driver gain 8.0
```

真实串口模式下颜色只由下位机决定，用第 2.1 节的两个服务切换。

<a id="no-hardware"></a>
## 5. 没有相机时自检（2 个终端）

| 终端 | 写什么 |
| --- | --- |
| A | `ros2 launch rm_bringup auto_aim.launch.py camera:=false` |
| B | `ros2 node list`、`ros2 run tf2_ros tf2_echo odom camera_optical_frame` |

没有图像源，不会出识别框；用于检查节点、参数和 TF 是否正常。

<a id="navigation"></a>
## 6. 开启全部功能（自瞄 + 导航 + 底盘 + 行为树）

设备：海康相机、Livox 雷达、下位机（云台和底盘）、场地地图。开始前停掉其他自瞄、导航、雷达进程。

| 终端 | 用途 | 写什么 |
| --- | --- | --- |
| 1 | 自瞄 + 云台（真实） | `ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false` |
| 2 | 雷达、定位、Nav2 | `ros2 launch rm_nav_bringup bringup_real.launch.py mode:=nav lio:=fastlio localization:=icp world:=RMUL lio_rviz:=false nav_rviz:=true` |
| 3 | 底盘 | `ros2 launch roborts_base base.launch.py` |
| 4 | 行为树 | `ros2 launch rm_behavior_tree rm_behavior_tree.launch.py style:=RMUL_2026` |
| 5 | 检查 | `ros2 node list`、`ros2 topic list -t`、`ros2 run tf2_ros tf2_echo map base_link`、`ros2 topic hz /livox/lidar` |

注意：

- **同一串口只能有一个驱动**。终端 1 的 `auto_aim.launch.py virtual_serial:=false` 已经启动 RoboRTS；当前 `RoboRTS-Base/roborts_base/config/base.yaml` 只加载 `gimbal`。需要底盘时，在同一个 `base.yaml` 里启用 `chassis` 模块并复用终端 1 的实例，**不要再启动第二个 roborts_base**（终端 3 仅在导航单独运行、终端 1 未占用串口时使用）。
- 导航需要整车模型 TF。如果终端 1 的模型不满足导航要求，用下面命令单独发布整车模型（已经由其他入口发布时不要重复）：

```bash
mkdir -p log/manual
xacro pb_sentry/rm_nav_bringup/urdf/sentry_robot_real.xacro \
  xyz:="0.0 -0.2 0.35" rpy:="0 0 0" > log/manual/navigation.urdf
ros2 run robot_state_publisher robot_state_publisher log/manual/navigation.urdf
```

- 导航端口、模块、外参见 `RoboRTS-Base/roborts_base/config/base.yaml` 与 `pb_sentry/rm_nav_bringup/config/reality/measurement_params_real.yaml`。

<a id="diagnosis"></a>
## 7. 查看与排错（按需）

```bash
# 装甲板/目标是否有输出（可以为空）
ros2 topic echo /armor_detector/armors --once --qos-reliability best_effort
ros2 topic echo /armor_solver/target --once --qos-reliability best_effort

# 稳定化参数与诊断（阶段1-3）
ros2 param get /armor_detector stabilization.corner_filter_enabled
ros2 param get /armor_detector stabilization.show_raw_corners
ros2 topic echo /armor_detector/debug_stabilization --once

# 只读基线采集与检测计数
python3 scripts/aim_baseline.py --seconds 12
python3 scripts/diagnose_detection.py --seconds 12 --counters-only

# 角点稳定化逐帧数据（raw vs used 四角、alpha、lag），用于离线对比抖动
python3 scripts/aim_record_stabilization.py --seconds 10

# 无硬件自动检查
python3 scripts/check_virtual_launch.py
python3 scripts/check_pose_orientation.py
python3 scripts/check_roborts_protocol.py
```

<a id="orientation"></a>
## 8. 方向标签说明

`LEFT / RIGHT / FRONT / UNKNOWN` 表示装甲板法线相对视线的偏角，不是目标在画面左/右；`q` 是诊断质量分数，`UNKNOWN` 仍可能发布最优姿态。

## 9. 关闭顺序

先在预览窗口按 Q/Esc 关闭查看器，再按 `Ctrl+C` 依次停止：行为树 → 导航 → 自瞄 → 底盘。切换启动方式前先停掉旧实例，同一功能只运行一套。
