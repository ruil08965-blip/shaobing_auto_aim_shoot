# 自瞄延迟与抖动基线（L0）

本文件定义自瞄稳定化改造（任务书 v3）的 L0 基线与验收口径。阶段0 建立采集方法和字段定义；基线数值需要在实机上采集后填入，不能以编译通过、FPS 或历史离线微基准代替。

## 1. 采集环境与前提

- Ubuntu 22.04 / ROS 2 Humble；相机 1440×1080 全幅取流；检测与解算按 read.md 第 3 节启动（默认虚拟串口）。
- 采集脚本只读话题，不解码图像、不访问 TF，不进入检测/解算回调之外的路径。
- 采集前确认只有一套自瞄实例（启动互斥已提供），`debug=true`，`timing.enabled=true`。
- 采集时保持同一场景、同一曝光/增益、同一目标距离，连续采集不切换模式。

## 2. 采集话题与字段

| 话题/来源 | 字段 | 含义 |
|---|---|---|
| `/armor_detector/armors` | 每帧装甲板数、位姿位置、四元数 | 检测/PnP 输出；视线角由光学系位置计算（yaw=atan2(x,z)，pitch=atan2(y,|x,z|)） |
| `/armor_solver/debug_tracking` | `reason`、`measurement_matched`、`prediction_only`、`position_residual`、`yaw_residual` | 三维跟踪接受/拒绝与残差 |
| `/armor_solver/target` | 位置/速度/yaw/v_yaw | 解算目标状态 |
| `/armor_solver/cmd_gimbal` | yaw/pitch/yaw_diff/pitch_diff/distance/fire_advice | 实际发送给下位机的指令（度） |
| `/armor_detector/timing` | `tf_ms`、`detect_ms`、`pnp_ms`、`armors_publish_ms`、`callback_to_result_ms`、`result_frame_age_ms` | 现有阶段耗时（约 2 秒窗口，P95 取最近最多 256 样本） |
| `/camera_driver/timing` | `sdk_wait_ms`、`pixel_convert_ms`、`image_publish_ms` | 相机取流与发布 |
| `/armor_detector/preview_timing` | `queue_wait_ms`、`render_ms`、`image_publish_ms` | 预览（仅显示，不属于控制链路） |
| `/armor_solver/timing`（阶段4 新增） | `solve_ms`、`guard_ms`、`frame_age_ms` | 解算与指令保护耗时 |

## 3. 采集命令

```bash
cd "$(git rev-parse --show-toplevel)/shao-bing-zimiao"
source scripts/env_auto_aim.bash

# 话题自检（5 秒）
python3 scripts/aim_baseline.py --check

# 基线采集（12 秒，输出 log/aim_baseline_<时间>/summary.json）
python3 scripts/aim_baseline.py --seconds 12

# 需要保存原始样本时（有界，仅最近 500 条）
python3 scripts/aim_baseline.py --seconds 12 --write-samples
```

## 4. 场景与记录表

每次采集中只做一种动作，同一动作重复 3 次取中位数；A/B 前后各采一轮。

| 场景 | 操作 | 记录要点 |
|---|---|---|
| 静止 | 目标静止在画面中央约 3 m | 四角/视线角/指令的标准差（抖动主体） |
| 慢转 | 靶车以较低角速度自转 | 检出率、帧间位移连续性、是否系统性误拒 |
| 快转 | 靶车快速自旋/横移 | 动态滞后、指令变化率、有效观测率 |
| 侧视极限 | 缓慢转到接近侧面 | 允许漏检；记录拒绝原因分布，不应把正常梯形判为异常 |
| 丢帧/遮挡 | 短暂遮挡 0.1~0.3 s | TEMP_LOST→恢复行为、指令是否突变 |
| 实机云台（有下位机时） | 正常跟随 | NUC 指令与 `/recive_angle_` 反馈分别记录 |

## 5. 基线数值（待实机采集后填写）

> 本机当前无相机输入，以下数值留空。禁止把历史离线微基准或预览 FPS 当成端到端基线。

| 指标 | 静止 | 慢转 | 快转 | 备注 |
|---|---|---|---|---|
| 检出帧率（有 Armors 帧 / 总帧） |  |  |  | 相机与检测不限速，以时间戳计 |
| 视线角帧间差 P50/P95（°） |  |  |  | 来自 `aim_baseline.py` `detector.frame_to_frame_yaw_deg` |
| 视线距离帧间差 P50/P95（m） |  |  |  | 同上 |
| 指令 yaw/pitch 帧间差 P50/P95（°） |  |  |  | 来自 `solver.cmd_frame_to_frame_*` |
| 指令年龄 P50/P95（ms） |  |  |  | `command_age_ms`，非端到端延迟 |
| `detect_ms` / `pnp_ms` P50/P95（ms） |  |  |  | `/armor_detector/timing` |
| `result_frame_age_ms` P50/P95（ms） |  |  |  | 覆盖 header 之后到结果发布 |
| 跟踪匹配率 |  |  |  | `debug_tracking.measurement_matched` 比例 |
| 输出保留率（改造前后对比） |  |  |  | 正常序列不得因门控掉框 |

## 6. 新增阶段计时（阶段1-4 接入后填写）

| 标签 | 所属节点 | 含义 | 预算（P95） |
|---|---|---|---|
| `gate_ms` | armor_detector | Gate-A 角点质量门（阶段1已接入） | ≤ 0.1 ms |
| `filter_ms` | armor_detector | 自适应角点滤波（阶段3已接入） | ≤ 0.05 ms |
| `pnp_guard_ms` | armor_detector | PnP 后位姿连续性（阶段1已接入） | ≤ 0.05 ms |
| `guard_ms` | armor_solver | Guard-D 指令保护（阶段4） | ≤ 0.05 ms |

新增模块合计预算 **P95 ≤ 1 ms**（任务书初版工程预算），以实机 A/B 为准。

## 7. 口径与限制

- 视线角由位姿位置计算，只用于帧间相对比较，不是板面欧拉角、不是真值。
- 帧间一阶差分同时包含真实运动与抖动，必须按场景解读；静止场景的帧间差才近似纯抖动。
- `result_frame_age_ms` / `command_age_ms` 使用主机时钟与消息时间戳，且图像 header 在像素转换后赋值，不包含曝光、SDK 等待与查看器显示，不等于曝光到执行的端到端延迟。
- 跨 NUC–STM32 时钟未同步时，两端绝对时间戳不能直接相减。
- 预览 FPS 只反映显示刷新，不代表控制链路更新率。
- 历史数值（如 CHANGELOG 中各轮离线微基准）条件不同，只能作参考，不能作为本轮基线或验收依据。
