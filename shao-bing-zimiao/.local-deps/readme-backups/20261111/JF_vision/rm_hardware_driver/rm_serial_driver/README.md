# rm_serial_driver

本包仅保留虚拟串口节点 `fyt::serial_driver::VirtualSerialNode`，用于无硬件调试。
旧 FYT 真实串口驱动、定长包协议、传输器及相关测试已删除。
真实串口通信统一使用 `roborts_base`，配置为
`RoboRTS-Base/roborts_base/config/base.yaml`。

## 虚拟串口

可执行文件：`virtual_serial_node`。节点不打开物理串口，按参数发布模拟姿态，
并通过 `SetMode` 服务通知检测和解算节点切换视觉模式。

发布话题：

- `serial/receive`（`rm_interfaces/msg/SerialReceiveData`）：模拟下位机反馈。
- `/tf`：`odom` 到云台子坐标系及 `odom_rectify` 的坐标变换。

参数：

| 参数 | 默认值 | 用途 |
| --- | --- | --- |
| `roll` / `pitch` / `yaw` | `0.0` | 模拟姿态，单位为度 |
| `vision_mode` | `0` | 视觉模式 |
| `child_frame` | `gimbal_link` | 云台子坐标系；独立自瞄入口设为 `aim_link` |
| `has_rune` | `true` | 是否调用打符模式服务；独立自瞄入口设为 `false` |

使用独立自瞄入口时，`virtual_serial:=true` 选择本节点，
`virtual_serial:=false` 选择 RoboRTS 真实串口；两者互斥。
虚拟节点参数位于 `JF_vision/rm_bringup/config/node_params/virtual_serial_params.yaml`。
