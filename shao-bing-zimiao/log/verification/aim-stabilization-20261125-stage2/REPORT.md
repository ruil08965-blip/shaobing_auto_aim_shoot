# 2026-11-25 自瞄稳定化阶段2：NIS 创新门控与 ArmorJump 加固（解算侧）

## 1. 目标与边界

- 目标（任务书 v3 阶段2）：异常测量不得写入三维滤波器；换板跳变不得在缺乏位置/角度合理性检查时直写状态；为后续实机标定提供 NIS 与拒绝原因诊断。
- 边界：**识别链零改动**（检测/分类/二维选择/PnP/BA/补救/预览几何、模型、相机标定），运动模型 `motion_model.hpp` 未改；只改解算侧 EKF 工具、Traker、消息字段、节点参数与测试。
- **默认行为不变**：`tracker.nis_gate_enabled=false`；`armor_jump_guard=true` 只拦截"位置残差超门限的 yaw 跳变"，不改变正常换板路径。

## 2. 实现

| 文件 | 改动 |
|---|---|
| `rm_utils/include/rm_utils/math/extended_kalman_filter.hpp` | 新增 `updateGated(z, nis_threshold)`：计算 `ν = z - z_pri`、`S = H P_pri Hᵀ + R`、`NIS = νᵀS⁻¹ν`；超阈值/数值无效/非法阈值时不写 `x_post`/`P_post`，返回 `{accepted, nis, state}`；新增只读 `posterior()`。原 `update()` 一行未改 |
| `armor_solver/include/armor_solver/armor_tracker.hpp` | 新增 `nis_gate_enabled=false`、`nis_threshold=13.28`、`armor_jump_guard=true`、`max_armor_jump_yaw=2.8274` |
| `armor_solver/src/armor_tracker.cpp` | 匹配分支按开关走 `updateGated`；拒绝时 `reason=INNOVATION_GATE`、按未匹配处理（TEMP_LOST，交既有短时预测），不写位置/速度；ArmorJump 需同时满足 `位置残差 < max_match_distance_` 与 `|yaw 跳变| ≤ max_armor_jump_yaw` 才直写状态；`diagnostic.nis` 初始化 -1 |
| `rm_interfaces/msg/TrackerDiagnostics.msg` | 追加 `INNOVATION_GATE=13` 常量与 `float64 nis`（未启用/不可用为 -1，绝不 NaN） |
| `armor_solver/src/armor_solver_node.cpp` | 声明并校验 `tracker.nis_gate_enabled / nis_threshold / armor_jump_guard / max_armor_jump_yaw` |
| `armor_solver_params.yaml` | 增加上述四个参数（注释说明默认与校准方式） |
| `armor_solver/test/test_nis_gate.cpp` | 新增 7 个用例（见下） |
| `CMakeLists.txt`（armor_solver） | 注册 `test_nis_gate` |
| `CHANGELOG.md` / `read.md` | 记录参数、诊断字段与开启建议 |

## 3. 测试

```bash
AUTO_AIM_BUILD_TESTING=ON bash scripts/build_auto_aim.bash \
  --packages-select rm_interfaces rm_utils armor_solver armor_detector
source scripts/env_auto_aim.bash
ctest --test-dir build/armor_solver --output-on-failure
ctest --test-dir build/armor_detector --output-on-failure
```

- 构建：4 个包全部通过。
- `armor_solver`：**7/7 CTest 通过**（`test_small_armor_input`、`test_tracking_recovery` 回归 + 新增 `test_nis_gate`）。
- `armor_detector`：**15/15 CTest 通过**（消息/工具头变更后无回归）。
- 识别链保护文件：29/29 哈希一致。

新增用例覆盖：
1. EKF 门控：5 m 级创新被拒且状态保持预测值；大阈值下接受且状态有限。
2. 小创新通过 13.28 阈值；非法阈值（0）不更新且 NIS=-1。
3. 门控默认关闭时保持原匹配路径（`MATCHED`、`nis=-1`）。
4. 门控开启后异常测量被拒（`INNOVATION_GATE`、`TEMP_LOST`、速度未被污染），关闭门控后正常观测恢复 `TRACKING`。
5. ArmorJump 守卫：位置残差 0.9 m + yaw 跳变被拒（`POSITION_GATE`，状态未被直写）。
6. 同一位置附近的合理换板仍产生 `ARMOR_JUMP`（保留既有语义）。
7. 守卫可关闭做 A/B 对照（恢复旧跳变处理）。

## 4. 已知限制

- NIS 门控默认关闭，本轮**没有实机数据**；阈值 13.28 只是 4 维测量 χ²99% 起点，需用 `diagnose_detection.py --counters-only` 观察 NIS 与拒绝原因后校准再开启。
- NIS 计算为 4×4 求逆，预计微秒级；本轮未实测新增耗时，阶段5 用 `/armor_solver/timing` 补充。
- 阶段1（角点质量门 + PnP 连续性）尚未实施；阶段2 与其相互独立，不依赖其输出。

## 5. 回滚

- 恢复 `before-stage2.tar.gz` 中的 9 个文件并删除 `test_nis_gate.cpp` 即可（构建后恢复默认行为）。
- 也可只改 YAML：`tracker.nis_gate_enabled=false`、`tracker.armor_jump_guard=false`，重启解算节点即回到旧行为。

## 6. 下一步

- 按用户安排继续：阶段1（Gate-A/PnP 连续性）或阶段3（角点滤波+预览双框）、阶段4（Guard-D）。阶段2 的 NIS 开关保持"观察模式"，等实机日志后再决定是否开启。
