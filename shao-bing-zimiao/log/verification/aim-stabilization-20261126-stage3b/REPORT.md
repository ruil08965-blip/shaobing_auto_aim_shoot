# 2026-11-26 阶段3加强：激进静态平滑、旋转/缩放自适应、预览去重拟合

## 1. 为什么要加强（依据）

上机反馈"仍然很抖"。我核对了这轮运行的两个客观证据：

- **日志**：18:49:57 启动的 `armor_detector` 日志明确输出
  `Stabilization: corner gate on, corner filter on, PnP continuity on; suspect policy skip; raw corner overlay on`，
  且 `/armor_detector/timing` 各 2 秒窗口里 `filter_ms` 均值≈0.00ms、p95≤0.01ms——**滤波确实在运行，且开销可忽略**。问题不在"没生效"，而在平滑强度与显示层。
- **录屏**（18:52:49）：预览里"RAW"标签存在，说明阶段3代码在跑；但该段录屏里目标本身在快速移动/旋转（相邻帧框角度变化数度，框中心帧间位移 p50≈5px），并且预览端仍对绿框做**逐帧重新找边拟合**（`refineCorners`，审计文档早指出的"第二套坐标"）。这两者都会让画面"看起来还在抖"。

结论：按"更激进"方向改三件事——更强静态平滑、旋转/缩放感知避免拖慢、绿框不再做预览端重拟合（让显示=控制真实用点）。

## 2. 改动

| 文件 | 改动 |
|---|---|
| `corner_stabilizer.hpp/.cpp` | 新增旋转/缩放感知：用前后帧四角的相似变换求角速度与尺度变化率，经 100ms 低通后作为快速跟随触发；`tau_static`/速度阈值可由参数调整 |
| `armor_detector_params.yaml` | `filter_tau_static_ms: 120`（约100fps时 alpha≈0.08）、`filter_tau_fast_ms: 6`、速度阈值 `0.12/2.0`、`filter_rot_ref_rad_s: 1.5`、`filter_scale_ref_per_s: 1.0`、`filter_motion_filter_tau_ms: 100`、`preview_refine_used_corners: false` |
| `preview_overlay.hpp` / 节点 | `drawPreviewResults` 增加 `refine_corners` 开关；默认关闭对绿框的重新找边拟合，绿框=过滤后实际送 PnP 的四角，灰框=同帧原始检测。**预览线程/队列/75FPS 限速未改，无插值/滞回/旧框保持** |
| `rm_interfaces/msg/StabilizationTarget.msg` | 追加 `used_corners[8]`（滤波后、实际送 PnP 的四角） |
| `scripts/aim_record_stabilization.py` | 新增：订阅 `/armor_detector/debug_stabilization`，把逐帧 raw/used 四角、alpha、lag、filtered 记录为 CSV |
| `test/test_corner_stabilizer.cpp` | 新增激进静态平滑（std 降幅>50%）与 120°/s 自转快速跟随（角度滞后<10°）用例；滞后回退用例隔离速度/旋转触发 |

行为说明：
- 静止/慢速：tau=120ms，强平滑；目标自转/逼近超过阈值时经低通后的角速度/尺度率会把 tau 拉回 6ms，避免"转起来跟不上"。
- 被 Gate 跳过、强制放行、超时、换目标的帧仍按原规则重置状态；滞后超过当前对角线 35% 仍回退原始。

## 3. 验证

- 构建：`rm_interfaces`、`armor_detector`、`armor_solver` 通过。
- 测试：检测包 **19/19 CTest 通过**，解算包 **7/7 CTest 通过**，识别链保护哈希 29/29 一致。
- 启动冒烟：参数读回 `filter_tau_static_ms=120.0`、`filter_rot_ref_rad_s=1.5`、`preview_refine_used_corners=false`；日志
  `Stabilization: corner gate on, corner filter on, PnP continuity on; suspect policy skip; raw corner overlay on; preview refine off`。

## 4. 下一步怎么测（需要实机数据）

1. 重新编译并重启自瞄（消息与节点都改了）：
   ```bash
   bash scripts/build_auto_aim.bash
   ros2 launch rm_bringup auto_aim.launch.py virtual_serial:=false   # 或虚拟
   ```
2. 目标静止、约 3m、画面中央，保持 10 秒，同时记录：
   ```bash
   python3 scripts/aim_record_stabilization.py --seconds 10
   ```
   发送生成的 `log/stabilization_*.csv`（以及可选的录屏）给我。
3. 想做 A/B 时：把 `corner_filter_enabled` 改成 `false` 重启，再录同样 10 秒；之后改回 `true`。
4. 我会用 CSV 计算：静止段 raw vs used 四角标准差（真实降噪量）、used 相对 raw 的滞后、filtered=false 比例；若仍抖再决定是否加"死区保持"或改为中心/尺寸/角度参数化滤波。

## 5. 限制

- 本次仍无静态实机数据；120ms 的平滑强度是否合适需 CSV 确认。
- 若取消预览重拟合后仍抖，说明抖动主要来自原始 `minAreaRect` 几何（识别链），下一步需要你确认是否做更结构性的稳定（死区、参数化滤波或识别侧形状约束）。
- 灰框与绿框都画在预览线程，渲染开销未单独量化（仅一次额外绘制）。
