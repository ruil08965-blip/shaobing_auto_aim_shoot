# 自瞄工作区：本机环境与运行说明

本说明对应 `/home/z/桌面/shaobing/shao-bing-zimiao`，环境核对日期：2026-11-11。
源码可以留在当前目录；脚本根据自身位置定位仓库，不依赖旧用户名或终端所在目录。
本机系统版本与原项目要求相同，但原机器的依赖安装目录、构建缓存和 VS Code 配置不能直接沿用。

## 本机环境

| 项目 | 本机配置 |
| --- | --- |
| 系统 | Ubuntu 22.04.5 LTS，x86_64 |
| ROS | ROS 2 Humble，`/opt/ros/humble` |
| Python | 系统 `/usr/bin/python3`，3.10.12 |
| 编译工具 | 系统 `/usr/bin/cmake` 3.22.1、GCC 11 |
| 系统库 | Eigen 3.4、OpenCV 4.5.4、Ceres 2.0、fmt 8.1、TBB 2021.5 |
| g2o | 官方 `20230806_git`，项目内安装 |
| Sophus | 官方 `1.22.10`，项目内安装 |
| 海康 SDK | `JF_vision/ros2_hik_camera/hikSDK/lib/amd64` |
| xacro | 优先使用系统 Humble 包，项目内解压包只作后备 |

第三方依赖统一装在 `.local-deps/install`，不再依赖原机器的 `/opt/g2o-new` 或 `/usr/local/share/sophus`。
依赖脚本固定上游提交，拒绝覆盖依赖源码的本地改动。
本机另外装有 `/usr/local` OpenCV 4.10；项目编译固定系统 OpenCV 4.5，环境脚本优先加载
系统 Python OpenCV，使它与 Humble 的 `cv_bridge` 保持一致。

## 打开 VS Code

推荐打开父目录中的 `shaobing.code-workspace`：

```bash
code "/home/z/桌面/shaobing/shaobing.code-workspace"
```

直接打开 `shaobing` 父目录或 `shao-bing-zimiao` 仓库目录也已配置。
C++ 扩展读取 `build/compile_commands.json`，使用每个源文件实际的宏、头文件目录和编译标准。
后备搜索路径包含 ROS、Eigen、OpenCV、SDK、各源码包及生成的消息头文件。
不再让 CMake Tools 把整个工作区当作一个 `pb2025_robot_description` 工程配置。

如果编辑器仍显示修改前的红线，在命令面板执行 `Developer: Reload Window`；必要时执行
`C/C++: Reset IntelliSense Database`。保持 C++ 诊断开启。
新终端默认使用 `Auto Aim (ROS 2 Humble)`，自动加载本项目环境；已经打开的旧终端需要手动 source。
Python 解释器固定为系统 Python，避免 Conda/venv 中的 Python 缺少 ROS 包。

## 安装依赖和编译

在仓库根目录执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
bash scripts/setup_auto_aim_deps.bash
bash scripts/build_auto_aim.bash
source scripts/env_auto_aim.bash
```

依赖脚本首次运行需要 GitHub 网络和已安装的 Eigen、fmt、SuiteSparse、编译工具；不执行 sudo。
构建脚本只构建自瞄、RoboRTS 驱动和消息接口，共 12 个包，不构建导航和行为树。
默认逐包构建，每包 2 个编译任务；可用 `AUTO_AIM_BUILD_JOBS=1` 降低并行度。
通过 VS Code 的 `Auto Aim: build` 任务（Ctrl+Shift+B）也可以编译。
编译完成后会自动合并各包的编译数据库。

### 中文路径与旧构建产物

本机 CMake 3.22/ROS Humble 的消息生成步骤用 `file(STRINGS)` 读取路径时，会截断中文目录名。
构建脚本因此把生成物放在 `~/.cache/shaobing/<工作区路径摘要>/build` 和 `install`，
仓库中的 `build`、`install` 是指向这些目录的链接。源码不移动，环境脚本仍从仓库入口加载。
可通过 `AUTO_AIM_BUILD_ROOT=/英文/绝对路径` 指定缓存父目录。
不同源码目录使用不同摘要，避免多个工作区共用缓存。

迁移时检测到旧 CMake 缓存或失效的安装软链接，会把原 `build`、`install` 保留到
`.local-deps/migration-backups/时间/`，再重新生成；不会批量改写旧产物中的用户名。
移动源码目录或清理缓存后重新运行构建脚本即可。

## 启动与调试

无相机、无下位机启动：

```bash
source scripts/env_auto_aim.bash
ros2 launch rm_bringup auto_aim.launch.py camera:=false
```

这会启动识别、解算、坐标变换和虚拟串口；没有图像输入时不会产生有效识别结果。
连接相机后用虚拟云台测试图像：

```bash
ros2 launch rm_bringup auto_aim.launch.py
```

需要真实下位机时，入口是：

```bash
ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false
```

真实串口配置在 `RoboRTS-Base/roborts_base/config/base.yaml`，应按实机设置 `/dev/serial/by-id/`。
固件协议、`enable_control` 及控制行为见 [RoboRTS 配置说明](README_ROBORTS_SETUP.md)。
当前配置中的设备路径属于原硬件，软件检查不能确认它与本机实际设备相符。

相机内参在 `JF_vision/rm_bringup/config/camera_info.yaml`，安装外参在
`JF_vision/rm_bringup/config/launch_params.yaml` 的 `odom2camera`。两者都需要实机校准。
本次环境修复未启动真实串口或实机控制。

### 查看图像和采集诊断

另开一个已加载环境的终端：

```bash
python3 scripts/view_image.py /image_raw
python3 scripts/view_image.py /armor_detector/result_img
```

查看器直接订阅 `sensor_msgs/Image`，使用 best-effort QoS；按 Q、Esc 或关闭窗口退出。
目标在相机画面中时，可采集诊断：

```bash
python3 scripts/diagnose_detection.py --seconds 12
```

采集文件保存在 `log/detection_时间/`，只订阅数据和读取参数。
`JF_vision/grab_frame.py` 默认把帧保存到自身目录下的 `frame_raw`，也支持 `--output /目标目录`。
整车入口的视频播放需要显式传入 `video_path:=/实际视频路径`，没有内置测试视频的旧用户路径。

## 环境检查与测试

```bash
python3 scripts/test_workspace_environment.py
python3 scripts/workspace_paths.py merge
rosdep check --from-paths JF_vision RoboRTS-Base behavior_tree/rm_decision_interfaces --ignore-src
```

需要构建和运行现有 C++ 单元测试时：

```bash
AUTO_AIM_BUILD_TESTING=ON bash scripts/build_auto_aim.bash
source scripts/env_auto_aim.bash
colcon test --build-base "$(realpath build)" --packages-select armor_detector armor_solver --ctest-args -R '^test_'
colcon test-result --test-result-base "$(realpath build)" --verbose
```

## 整车导航、行为树与仿真

`bringup.launch.py` 是整车入口，会加载导航、定位、行为树和其他驱动；单独运行自瞄使用上文的
`auto_aim.launch.py`。整个工作区的路径检查已覆盖这些源码，但本机没有安装完整整车依赖。
导航、Gazebo、PCL ROS、BehaviorTree 等缺包时，其源码仍会出现真实的缺头文件或缺包错误。
VS Code 的后备 includePath 不能代替安装依赖或生成消息。

完整系统依赖可先检查：

```bash
source /opt/ros/humble/setup.bash
rosdep check --from-paths JF_vision RoboRTS-Base pb_sentry behavior_tree pb2025_robot_description pb_omni_pid_pursuit_controller --ignore-src
```

安装发行版可解析的系统依赖需要有 sudo 权限的终端：

```bash
rosdep install --from-paths JF_vision RoboRTS-Base pb_sentry behavior_tree pb2025_robot_description pb_omni_pid_pursuit_controller --ignore-src -r -y --rosdistro humble --skip-keys "rmoss_gz_resources sdformat_tools xmacro libg2o"
```

上面的跳过项需要分别处理：`libg2o` 使用本项目固定版本，避免装回旧 API；
`rmoss_gz_resources`、`sdformat_tools`、`xmacro` 是 pb2025 仿真的外部资源/工具，
本机没有对应源码或已安装包。`xmacro` 不是自瞄使用的 `xacro`，不要混装替代。
Livox 驱动还需要 Livox-SDK2 的开发头文件和库。仅有仓库中的旧 `.so` 不等于完整 SDK。
没有安装这些项目时，不能宣称整车已构建或启动通过。

地图 YAML 的图像改为相对文件名，Nav2 行为树使用包共享目录，ICP 的 PCD 路径由启动参数提供。
第三方 TEB 目录中的 ROS 1 Python 示例与当前 ROS 2 运行入口不同，在 Humble 环境下会明确提示后退出。
FAST_LIO 和 Point-LIO 的日志/点云保存使用 `output_dir` 参数，不再写入编译时的源码目录。

## 日志与脚本

- ROS 日志默认在 `log/ros`；FYT 日志默认在 `log/fyt`。可通过 `ROS_LOG_DIR`、`FYT_LOG_DIR` 覆盖。
- 环境脚本仅影响当前终端，不修改 `~/.bashrc` 或系统自启动。
- `JF_vision/rm_upstart` 默认定位当前仓库，使用独立自瞄入口；整车入口需显式设置 `RM_LAUNCH_FILE`。
- 旧 RoboRTS ROS 1 脚本入口已有 ROS 2 适配提示/转发，不能使用原 Noetic Docker 镜像运行当前工程。

## 本次验证（2026-11-11）

- 自瞄范围 12 个包在本机重新构建通过，C++ 测试统计为 30 项通过。
- 迁移、软链接、环境脚本和编译数据库的 11 项回归检查通过。
- VS Code 使用重新生成的编译数据库；开启测试时包含 393 条有效编译记录。
- 虚拟自瞄完整启动通过，检测/解算/虚拟串口/robot_state_publisher 及 odom→camera TF 正常。
- 固定红色图片诊断连续两次通过，均识别 6 个装甲；仅测试进程覆盖识别颜色，保留实车 YAML。
- PTY 模拟串口验证通过，未连接真实下位机。
- 导航/行为树/仿真完成静态与启动对象检查；因缺少上述系统依赖，未做全量构建或实机验证。
