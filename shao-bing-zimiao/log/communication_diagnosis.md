# 通信检查结果（2026-10-27）

## 实际测量

- 电脑识别到相机：Hikrobot MV-CA016-10UC，USB 2bdf:0001。
- 电脑识别到串口：/dev/ttyACM0，FIREPHX USB SER，USB 0843:5740。
- 测量时没有 ROS 驱动占用该串口。
- 绕过 ROS，在 115200、8N1、raw 模式直接接收 6 秒，收到 0 字节。
- 未发送控制数据，测量结束后恢复串口参数并关闭设备。
- 原始记录：log/serial_capture.bin、log/serial_capture_summary.json。

因此当前没有证据表明姿态数据已到达电脑。字段顺序、ROS QoS 或 TF 参数无法解决零字节输入。

## 设备身份不一致

所给固件 bsp/cubemx/USB_DEVICE/App/usbd_desc.c 中：

- VID 为 1155（0x0483），PID 为 22336（0x5740）。
- Manufacturer 是 STMicroelectronics，Product 是 STM32 Virtual ComPort。
- MDK-ARM/standard.uvprojx 确实编译这份 usbd_desc.c。
- MDK-ARM/bin/standard.bin 与 build/MDK-ARM/standard.axf 中也能找到上述 ST 字符串，没有 FIREPHX / USB SER 字符串。

当前连接设备为 0843:5740，FIREPHX USB SER。若是 MCU 原生 USB 直连，这与提供的固件/二进制不一致；
若中间使用了 USB-UART 转换器，USB 名称代表转换器，仍需核对 MCU 对应的 UART 端口。
这条证据不能单独确定烧录错误，但必须先确认实际连接的接口与烧录版本。

## 所给固件的数据路由

application/init.c 根据 PB13 读取的 APP_CONFIG 状态选择应用：

- PB13=1：CHASSIS_APP，控制器地址 0x01；PC 地址 0x03 的路由为 usb。
- PB13=0：GIMBAL_APP，控制器地址 0x02；PC 地址 0x03 的路由为 can2_0x600_to_0x500。

readme.md 说明：插上模式跳线帽为底盘模块。云台模式不会直接把该姿态反馈送到自身 USB，
而是发往 CAN 路径。这种模式下单独将云台板 USB 接电脑，不等同于建立了姿态反馈链路。

需确认 USB 接的是哪块板、模式跳线/PB13 状态、实际烧录的工程或二进制，才能决定下一步修复。

## 用户补充

- 实际只有一块开发板，串口和相机均已连接。
- 用户确认烧录的是 sentry_2025_down_platform0 工程。
- 模式跳线/PB13 状态未知，需根据实物板确认，不能仅凭当前信息断言实际运行模式。
- 若单板实际进入云台模式，现有 PC 路由走 CAN 而非 USB；这与零字节输入现象相符。

## 最新结果：已打通（2026-10-27）

改为板载 Micro-USB 直连后，设备变为 0483:5740 STMicroelectronics STM32 Virtual ComPort，路径仍是 /dev/ttyACM0。
原先的 FIREPHX USB SER 是连接 UART1 的 USB 转串口设备，其身份与 MCU 固件不同属于正常情况。
给定源码中的 UART1 实际为 921600 波特的调试口，先前在转接模块上以 115200 接收的结果不能代表板载 USB 的状态。

当前原始 USB 数据采集：6 秒收到 20072 字节，解析出 836 条 CRC 正确的 24 字节 0x0301 姿态帧。发送者 0x01，接收者 0x03。
RoboRTS 驱动成功发布 /recive_angle_。真实联合启动中收到 172 条姿态、1440×1080 图像及装甲板话题消息，完整相机 TF 查询成功。
控制发送全程关闭，所有测试进程均已停止。

本次通信故障已通过连接板载原生 USB 解决；无需为当前已经能收发的链路修改 UART1 或模式选择。
