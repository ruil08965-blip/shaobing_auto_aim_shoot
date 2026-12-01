# 2026-11-26 自瞄稳定化阶段1：Gate-A 角点质量门与 PnP 位姿连续性

## 1. 目标与边界

- 目标（任务书 v3 阶段1）：在识别链输出之后拦截明显错误的角点观测，避免其进入 PnP；对 PnP 输出做物理合理性检查，避免单帧跳解传播到下游。
- 边界：**识别链零改动**（Detector/NumberClassifier/Single/MultiTargetSelector/ArmorPoseEstimator/BA/角度补救/预览几何、模型、相机标定）。新增逻辑全部放在新文件，并在 `armor_detector_node` 编排层挂接。
- 决策（已确认）：`suspect_policy=skip`——SUSPECT/INVALID 跳过本帧测量，交下游三维 EKF 短时预测；`pass` 仅保留为 A/B 对照。

## 2. 实现

| 文件 | 内容 |
|---|---|
| `include/armor_detector/corner_gate.hpp` / `src/corner_gate.cpp` | 只读评估：单帧合法性（有限、在图像内、凸、最短边/面积、点序）；按轨时序（相似变换残差单角离群、边长/面积变化率、中心关联门、歧义拒绝）；仅 VALID 且非歧义提交历史；`poseInputIndices()` 纯函数实现 skip/pass 策略 |
| `include/armor_detector/pose_continuity.hpp` / `src/pose_continuity.cpp` | PnP 后连续性：按 dt 计算位置步长/速度上界与 yaw 步长/转速上界；±180 环绕安全；超时/无历史按新目标接受；被拒不写历史、不伪造位姿 |
| `armor_detector_node.hpp/.cpp` | `initStabilization()` 声明只读参数；`imageCallback` 在 `detectArmors()` 后评估门控并生成 PnP 输入，PnP 后过滤位姿并同步过滤方向标签；预览绿框=实际进入 PnP 的观测；新增 `publishStabilizationDebug`；`resetDigitTracking` 同步重置门控状态；计时标签新增 `gate_ms`、`pnp_guard_ms` |
| `rm_interfaces/msg/StabilizationTarget.msg`、`DebugStabilization.msg` | 新诊断消息；话题 `/armor_detector/debug_stabilization`，有订阅者才发布 |
| `armor_detector_params.yaml` | `stabilization.*` 只读参数（默认 corner_gate=true、suspect_policy=skip、pnp_continuity=true） |
| `test/test_corner_gate.cpp`（11 例）、`test/test_pose_continuity.cpp`（7 例） | 覆盖对应用例（见第 3 节） |
| README / read.md / CHANGELOG / docs/aim_latency_baseline.md | 同步文档 |

## 3. 测试与验证

```bash
AUTO_AIM_BUILD_TESTING=ON bash scripts/build_auto_aim.bash \
  --packages-select rm_interfaces armor_detector armor_solver
source scripts/env_auto_aim.bash
ctest --test-dir build/armor_detector --output-on-failure
ctest --test-dir build/armor_solver --output-on-failure
```

- 构建：`rm_interfaces`、`armor_detector`、`armor_solver` 通过。
- 检测包 **17/17 CTest 通过**（既有 15 项无回归 + 新增 `test_corner_gate` 11 例、`test_pose_continuity` 7 例；cppcheck/xmllint/clang_format 通过）。
- 解算包 **7/7 CTest 通过**（阶段2改动回归通过）。
- 识别链保护文件：29/29 哈希一致。
- 无相机虚拟启动冒烟（`ROS_DOMAIN_ID=77 ros2 launch rm_bringup auto_aim.launch.py camera:=false`）：节点启动、参数读回 `true / skip / true`、`/armor_detector/debug_stabilization` 话题存在、日志 `Stabilization stage1: corner gate on, PnP continuity on; suspect policy skip`。

用例覆盖：
- Gate：首帧无历史 VALID；静止序列持续 VALID；单角尖峰→SUSPECT 且不写历史、恢复帧仍与旧历史比较通过；正常透视梯形不被拒；快速刚性运动不被拒；远中心跳变按新轨处理（不误拒，交下游门限）；NaN/自交/退化→INVALID；时间戳回滚重置；关联歧义不更新不拒绝；skip/pass 策略；非法选项抛错。
- 位姿连续性：首帧接受、平滑序列保持；大步长被拒；180° 翻转被拒、80° 快速自旋接受；±180 环绕不算整圈；超时重置；NaN 被拒；被拒测量不进入历史。

## 4. 行为与限制

- 默认开启后，仅在"明显异常"时跳过测量：单帧非法几何、单角/边长/面积时序跳变、关联歧义不拒绝、位姿物理不可能跳变。正常透视变形与快速刚性运动都有专门用例保证不误拒。
- 被跳过目标当帧不画绿框、无位姿，交由下游 `TEMP_LOST` 短时预测（≤0.25s）；这是任务书要求的"拒绝不可靠观测"，不是识别失败。
- 阈值为保守初值，未做实机误拒率、输出保留率与 `gate_ms`/`pnp_guard_ms` 的 P50/P95 验收；需在实机用 `/armor_detector/debug_stabilization` 与 `diagnose_detection.py` 观察后校准。
- 全部关闭（`corner_gate_enabled=false`、`pnp_continuity_enabled=false`）时行为与改造前一致。

## 5. 回滚

- 首选：YAML 关闭两个开关并重启检测器（无需重编译）。
- 代码级：恢复 `before-stage1.tar.gz` 中的文件并删除 8 个新增文件。

## 6. 下一步

- 阶段3（角点自适应滤波 + 预览双框）、阶段4（Guard-D 指令保护）待做；阶段1 的门控状态与原始四角已通过 `DebugStabilization` 提供，可直接用于阶段3 的滤波输入与对照显示。

## 7. 安全阀追加（2026-11-26，用户要求前端视觉不掉帧）

### 实现

- `CornerGateOptions::max_consecutive_rejections`（默认 `2`）：同一轨迹连续被拒的帧数达到该值后，本帧**强制放行原始四角**（`FORCED_PASS` 原因位、`forced_pass=true`），并在 `commit` 时用该帧几何**重建轨迹历史**，避免历史与真实观测长期不一致造成持续拒绝。语义：`0`=对所有时序异常放行（只统计，等价于时序异常的 pass）；`1`=最多连拒 1 帧；`2`=默认，最多连拒 2 帧。
- `CornerGate::commit` 在拒绝帧累计连续拒绝计数，VALID 帧重建/更新历史时计数归零；单帧几何非法（NaN/越界/自交/退化）不受安全阀豁免，仍直接 INVALID。
- `preview_overlay.hpp` 新增 `drawSkippedCorners`（灰细框 + SUSPECT/INVALID 文字），节点 `PreviewJob` 携带被跳过的原始检测与标签，`renderPreview` 在绿框之后叠加。灰色框仅显示，不参与 PnP/控制；绿框仍只代表实际进入 PnP 的观测。
- YAML 新增 `stabilization.gate_max_consecutive_rejections: 2`；节点启动时读取并校验。

### 效果

- 连续跳帧上限为 2 帧（约 66ms@30fps），第 3 帧强制放行并重建历史，前端视觉不会出现长时间掉框；被跳过的 1~2 帧也有灰色原始框显示，不会"整框消失"。
- 下游三维 EKF 仍按短时预测兜底（`TEMP_LOST`，≤1.0s），云台跟随不中断；恢复后直接 `TRACKING`。

### 验证

- 新增用例：`test_corner_gate` 安全阀连拒两帧后强制放行、重建历史后不再触发；`max_consecutive_rejections=0` 全部放行仅统计；单帧非法几何不受豁免；`test_preview_skipped` 灰色框绘制与输入不被修改、空/非法输入不绘制。
- 构建 `armor_detector` 通过；检测包 **18/18 CTest 通过**，解算包 **7/7 CTest 通过**；无相机启动冒烟读回 `gate_max_consecutive_rejections=2`，stage1 日志正常。
- 识别链保护文件哈希仍一致；本追加未改动识别链与解算逻辑。

### 限制

- 安全阀放行的是"被门控认为是异常、但持续出现"的原始几何；若该异常来自真实坏点且持续，最多每 3 帧会有 1 帧异常测量进入 PnP。默认 2 是"连续性优先"的折中，实机如发现异常测量污染明显，可调为 1（每 2 帧放行 1 次）或先改回 `suspect_policy=pass` 观察。
