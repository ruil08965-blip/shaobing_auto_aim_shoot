# 2026-11-26 自瞄稳定化阶段3：低延迟角点滤波与预览双框

## 1. 目标与边界

- 目标（任务书 v3 阶段3，G1 减抖）：在识别链输出之后、PnP 之前对四角做**逐帧低延迟滤波**，减少静止/慢速时的角点抖动；预览实现"绿框=实际送 PnP 的滤波后四角、灰框=同帧原始检测四角"，让"看到的框"与"控制用的点"一致，并能肉眼验证滤波效果。
- **约束（用户明确要求）**：不允许为了"看着顺"增加前端显示流畅性。本阶段**未改动**预览线程、队列、`preview.max_fps=75` 限速；**未新增**任何显示端平滑、插值、滞回或旧框保持；灰框只是同帧原始四角的对照绘制，绿框是控制链真实使用点。
- 识别链（Detector/NumberClassifier/Single/MultiTargetSelector/ArmorPoseEstimator/BA/角度补救/预览几何）、相机标定、解算器、运动模型均未改动。

## 2. 实现

| 文件 | 内容 |
|---|---|
| `include/armor_detector/corner_stabilizer.hpp` / `src/corner_stabilizer.cpp` | 一阶自适应 EMA：`alpha = 1 - exp(-dt/tau)`；`tau` 由静止 35ms 到快速 6ms 按归一化速度 `|中心位移|/(对角线×dt)` 插值；逐轨迹独立状态；仅 VALID 更新；超时/换目标/强制放行/滞后超限时回退原始并重建；滤波后检查凸性与面积 |
| `armor_detector_node.hpp/.cpp` | Gate-A 之后、PnP 之前调用；`pose_armors` 四角替换为滤波结果；`PreviewJob` 增加同帧原始框与 `show_raw_corners`；计时新增 `filter_ms`；`DebugStabilization` 发布滤波字段 |
| `preview_overlay.hpp` | 复用灰色框绘制（`drawSkippedCorners` 增加默认标签参数），已使用目标的原始四角画 `RAW` 灰框 |
| `rm_interfaces/msg/StabilizationTarget.msg` / `DebugStabilization.msg` | 只追加滤波诊断字段（filtered/reset/fallback/alpha/lag/track_age 与汇总计数） |
| `armor_detector_params.yaml` | `stabilization.corner_filter_*`、`show_raw_corners` |
| `test/test_corner_stabilizer.cpp` | 9 个回归用例 |

### 滤波行为

- 静止/慢速：`tau=35ms`，按检测帧率自动适配真实 `dt`（例如 100fps、dt≈10ms 时 alpha≈0.25，白噪声标准差理论降幅约 60%）。
- 快速运动：归一化速度升高后 `tau` 插值到 6ms，alpha≈0.8~1.0，基本跟随原始，不拖慢。
- 只在 Gate-A 判为 VALID 的帧更新状态；SUSPECT/INVALID 不更新；Gate 安全阀强制放行的帧直接以原始重建状态。
- 滞后保护：若滤波结果与当前原始四角偏差超过**当前对角线 35%**，或滤波后非凸/退化，本帧回退原始并重置，绝不把过期形状送进 PnP。
- 空帧不输出历史；每帧独立可算，不使用任何未来帧。

## 3. 预览双框

- 绿粗框 + P0~P3 + 数字：**滤波后四角**，本帧实际进入 PnP/控制。
- 灰细框（`RAW`）：同一帧同一目标的**原始检测四角**，仅对照显示；`stabilization.show_raw_corners=false` 可关闭。
- 灰细框（`SUSPECT/INVALID`）：被 Gate 跳过、本帧无位姿的原始检测（阶段1已有）。
- 预览线程/限速/队列未改；灰框只多一次绘制调用，不参与控制。

## 4. 测试与验证

```bash
AUTO_AIM_BUILD_TESTING=ON bash scripts/build_auto_aim.bash \
  --packages-select rm_interfaces armor_detector armor_solver
source scripts/env_auto_aim.bash
ctest --test-dir build/armor_detector --output-on-failure
ctest --test-dir build/armor_solver --output-on-failure
```

- 构建：`rm_interfaces`、`armor_detector`、`armor_solver` 通过。
- 检测包 **19/19 CTest 通过**（既有 18 项无回归 + 新增 `test_corner_stabilizer` 9 例；cppcheck/xmllint/clang_format 通过）。
- 解算包 **7/7 CTest 通过**。
- 识别链保护文件 **29/29 哈希一致**。
- 无相机启动冒烟：参数读回 `corner_filter_enabled=true`、`filter_tau_static_ms=35.0`、`filter_tau_fast_ms=6.0`、`show_raw_corners=true`、`gate_max_consecutive_rejections=2`；日志 `Stabilization: corner gate on, corner filter on, PnP continuity on; suspect policy skip; raw corner overlay on`。

新增用例：
1. 静止 + 周期性噪声：滤波后四角标准差 < 原始的 70%。
2. 2px/帧斜坡：稳态滞后为正且有上界（<15px，设计估算约 4~5px）。
3. 2000px/s 快速运动：alpha>0.7、滞后 <10px。
4. 强制放行/重置帧原样输出并重建状态，下一帧恢复滤波且滞后 <1px。
5. 换目标（数字变化）首帧不滤波。
6. 时间戳回退重置状态。
7. 同数字邻目标关联歧义时透传原始、不串状态。
8. 形状突缩导致滞后超限时回退原始并记录 fallback/reset。
9. 空帧不发历史，后续帧仍可继续滤波。

## 5. 限制

- 降噪与滞后指标来自离线单测，**未做实机静止/慢转/快转 A/B**；`tau`/阈值需用实机日志校准（`/armor_detector/debug_stabilization` 可见 alpha、lag、filtered）。
- 极端侧视/遮挡仍可能被 Gate 拒绝（安全阀最多连拒 2 帧，之后强制放行并重建）。
- 灰框只在 debug 预览存在时绘制；预览渲染耗时未单独量化（仅一个额外绘制调用，出现在预览线程）。
- 预览 75FPS 限速未变；滤波在检测帧率上运行，两者互不影响。

## 6. 回滚

- 首选：`stabilization.corner_filter_enabled=false` 重启 → 回到阶段1行为（绿框=原始四角、无 RAW 灰框）。
- 单独关灰框：`stabilization.show_raw_corners=false`。
- 代码级：恢复 `after-stage3/` 快照中的文件并删除 `corner_stabilizer.hpp/.cpp` 与 `test_corner_stabilizer.cpp`。

## 7. 下一步

- 阶段4（Guard-D 指令保护）或先上实机：用 `/armor_detector/debug_stabilization` + `scripts/aim_baseline.py` 采集静止/慢转/快转，校准 `filter_tau_*` 与 Gate 阈值，完成 G1 的实机 A/B。
