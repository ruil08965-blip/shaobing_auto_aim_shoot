# RoboRTS-Base 与自瞄接入流程

本机工作目录：`/home/z/桌面/shaobing/shao-bing-zimiao`。环境修复与首次构建见 [自瞄工作区说明](README_AUTO_AIM.md)。

此配置对应你提供的 `sentry_2025_down_platform0` 固件：`0xAA` 帧头、12 字节包头、
2 字节命令号、数据、4 字节 CRC32，包头内含 CRC16。
真实串口统一使用此 RoboRTS 协议；旧 FYT 定长包串口实现已删除。
`private0` 是串口输出浮点文本的电机调试工程，不能使用此协议通信。

## 1. 加载环境

每开一个 Bash 终端，都先执行：

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
source scripts/env_auto_aim.bash
```

环境脚本加载 ROS 2 Humble、本项目的 `install` 和 `.local-deps/install`。
xacro 优先使用系统安装，项目内解压包只作后备；请统一通过环境脚本加载，确保动态库和 Python 路径一致。

## 2. 配置串口与模块

编辑 `RoboRTS-Base/roborts_base/config/base.yaml`：

```yaml
roborts_base:
  ros__parameters:
    serial_port: /dev/ttyACM0
    baud_rate: 115200
    load_module: [gimbal]

gimbal:
  ros__parameters:
    timestamp_offset: 0.006
    enable_control: false
```

参数作用：

| 参数 | 作用 |
|---|---|
| `serial_port` | 实际设备路径；设备重新插拔后需确认是否改变 |
| `baud_rate` | 串口波特率；本机设为 115200、8N1。提供的固件使用原生 USB CDC，线路编码设置未转发到 UART；如果换成 USB 转 UART，必须与 MCU UART 波特率一致 |
| `load_module` | 默认只启动自瞄需要的 `gimbal`。还可配置 `chassis`、`referee_system`；这些模块未进行本次实机验证 |
| `timestamp_offset` | 给姿态 TF 时间戳增加的秒数；当前为 6 ms，需按实际延迟调整 |
| `enable_control` | `false` 时处理姿态反馈和 TF，不发送云台、目标转发、摩擦轮或射击控制命令；SDK 初始化仍会查询固件版本 |

可用以下命令确认设备与权限：

```bash
ls -l /dev/ttyACM* /dev/serial/by-id/
id -nG
```

当前 SDK 设备地址为上位机 `0x03`，云台模块收发的控制器地址为 `0x01`，
对应提供固件的底盘应用模式。如果实际板上使用的是云台地址 `0x02`，还需适配设备地址；
端口能打开并不代表地址或固件版本一定匹配。

## 3. 编译

```bash
bash scripts/build_auto_aim.bash
source scripts/env_auto_aim.bash
```

构建范围是 `JF_vision`、`RoboRTS-Base` 和 `rm_decision_interfaces`，共 12 个包。
只引入行为树使用的消息定义，不构建导航或行为树算法。
脚本使用系统 CMake 3.22，并限制并行编译任务以降低内存占用。

已有 YAML 文件使用符号链接安装，修改保存后重启对应程序即可。
新增文件或修改 C++ 后需要重新编译。

## 4. 先检查真实串口反馈

停止其他占用相同端口的串口程序，以及已运行的 RoboRTS 驱动实例。
在终端 1 启动 RoboRTS 驱动：

```bash
ros2 launch roborts_base base.launch.py
```

保持终端 1 运行，在终端 2 加载环境后检查：

```bash
ros2 topic echo /recive_angle_ --once
ros2 run tf2_ros tf2_echo odom aim_link
```

`/recive_angle_` 是代码原有的话题名称，拼写中的 `recive` 沿用原项目。
其中 pitch、yaw 为角度制；该驱动没有发布旧驱动的 `/serial/receive`。

如果反馈命令一直等待，应检查下位机烧录版本、数据发送、地址和 CRC 格式。
原机器在 2026-10-27 改为开发板 Micro-USB 直连后曾验证真实反馈成功，
当时 `/dev/ttyACM0` 识别为 `0483:5740 STMicroelectronics STM32 Virtual ComPort`。
该记录不代表 2026-11-11 本机已经完成实机联调，当前设备应重新确认。
6 秒原始采集中收到 20072 字节，解析出 836 条 CRC 正确的 `0x0301` 帧，
发送地址为 `0x01`、接收地址为 `0x03`，与当前驱动匹配。
不要把之前连接 UART1 的 `FIREPHX USB SER` 转接模块当成板载 USB 数据口。
给定固件的 UART1 是 921600 波特的调试口；若改走 UART1，需要另行适配下位机收发和路由。

## 5. 接入相机和自瞄

先停止步骤 4 的独立驱动，再执行：

```bash
ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false
```

此时启动入口会创建 RoboRTS 驱动、相机、装甲板识别、解算和相机静态 TF。
同一个串口由这一个 RoboRTS 驱动实例使用。
相机标定和安装外参仍由 `JF_vision/rm_bringup/config` 中的原配置提供。

只接真实串口、不接相机：

```bash
ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false camera:=false
```

完全不接硬件，使用虚拟串口：

```bash
ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=true camera:=false
```

可通过 `roborts_params:=/绝对路径/base.yaml` 指定另一份参数文件。

## 6. 控制发送开关

当前默认 `enable_control: false`，因此可以先检查真实反馈与识别结果，云台不会因本驱动的
自瞄话题而收到控制帧。若需发送控制指令，将 `base.yaml` 中该项改为 `true` 后重启。
运行时也可以用 ROS 参数服务修改这一项。

提供的下位机 `application/gimbal/gimbal_cmd.c` 按 `distance > 0` 直接下发开火标志，
未检查收到的 `fire_advice`。因此 `enable_control: true` 可能同时触发其现有开火逻辑。
上位机已去掉原先自动追加的 `0x0305` 连续射击命令，但这不能改变固件的 `0x0306` 行为。
真实控制联调前需要先处理或确认该固件逻辑；本次没有修改、编译或烧录下位机。

## 本次具体修改

1. 将硬编码串口改为 ROS 2 参数，并使 `base.yaml` 中的模块选择生效。
2. 新增 ROS 2 的 `base.launch.py`；原 `base.launch` 保留，属于旧 ROS 1 启动格式。
3. 修正 ROS 1 的消息指针类型，补齐 ROS 2 包依赖，移除 SDK 源文件重复编译。
4. 云台指令订阅改为 `SensorDataQoS`，与自瞄解算的 best-effort 发布匹配。
5. 在每次姿态反馈时应用 TF 时间偏移，并避免不同反馈回调相互修改 TF 子坐标系。
6. 新增控制发送开关；保留 `0x0306` 的字段顺序和单位转换，拒绝非有限值或超出 int16 范围的指令。
7. 真实自瞄入口切换至 RoboRTS 协议；保留原来的虚拟串口模式。

## 验证结果（2026-10-27）

- 12 个包全部编译通过；SDK 原有的模板不完整类型警告仍存在。
- 用所提供固件 `mf_crc.c` 生成姿态参考帧，经过 PTY 模拟串口送入真实驱动。
- 验证错误 CRC 被丢弃、分段收包成功、反馈单位正确、完整相机 TF 链可查询。
- 验证只接收模式不发送控制帧。
- 在模拟串口中开启控制，验证 best-effort 消息能生成 29 字节的 `0x0306` 帧，
  字段顺序、缩放和 CRC 正确，且不额外发送 `0x0305`。
- 验证 NaN 指令被拒绝。测试结束后所有测试节点已退出。
- 改为原生 USB 直连后，真实 `/recive_angle_` 反馈成功。
- 已联合验证真实相机和下位机：收到 1440×1080 图像、姿态反馈及装甲板识别输出话题，
  `odom -> camera_optical_frame` 可查询。仅验证通信和节点链路，不代表目标识别精度或云台控制已标定。
- 联合测试保持 `enable_control: false`，测试结束后已停止所有测试节点。

真实设备的测试记录：`log/serial_decoded_summary.json`、
`log/hardware_feedback_check.log`、`log/hardware_autoaim_summary.json`。

复现模拟验证：

```bash
source scripts/env_auto_aim.bash
python3 scripts/check_roborts_protocol.py
```

此脚本只打开它自己创建的 `/dev/pts/*` 模拟串口，不打开 `/dev/ttyACM0`。
测试日志位于 `log/roborts_protocol_check.log`。
