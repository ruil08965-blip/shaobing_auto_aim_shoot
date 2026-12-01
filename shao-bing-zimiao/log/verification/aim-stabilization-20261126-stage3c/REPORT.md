# 2026-11-26 阶段3再加强：400ms 静态平滑 + 死区保持

## 1. 依据（用户 10 秒静止 CSV + 相机未装云台）

数据文件：`log/stabilization_20261126_193710.csv`（813 行 / 813 帧 / 10.0s / ≈81fps，单目标数字 7）。

| 指标 | 实测 |
|---|---|
| `alpha` | mean 0.127，p50 0.093（与 120ms / 81fps 一致） |
| `lag_px` | p50 0.00，p95 0.23，max 11.81 |
| 原始中心 std | (1.34, 0.47) px；帧间步长 mean 0.119px |
| 原始角点 std | P0 (3.64, 0.64)、P1 (0.67, 0.11)、P2 (1.13, 1.48)、P3 (3.13, 1.03) px |
| 原始框宽/高 std | (0.45, 0.88) px；角度 std 1.28° |
| 滤波后中心 std | (1.23, 0.46) px（几乎无变化） |

结论：
- **识别原始角点本身已很稳**（帧间 0.1px 量级），120ms EMA 没有多少随机噪声可去除；
- 残差主要是 **0.3~1Hz 的低频形状/角度摆动**（少数角点 std 到 3.6px、角度 1.3°），线性 EMA 对低频几乎无抑制；
- 用户补充"相机已从云台拆下"：手持/移动相机带来的画面运动是**真实运动**，滤波按设计跟随，不应抵消，否则瞄准会滞后。

## 2. 本轮改动

| 参数/代码 | 内容 |
|---|---|
| `stabilization.filter_tau_static_ms` | 120 → **400**（静态强制平滑；约 81fps 时 alpha≈0.03） |
| `stabilization.filter_hold_px` | 新增，默认 **1.0**：无速度/旋转/缩放触发且原始角点相对上次输出最大偏差 ≤1px 时**冻结输出**；偏差积累超过阈值后平滑跟上；快速触发激活时自动绕过死区 |
| `corner_stabilizer.*` | 实现死区保持；`validate` 增加 hold 校验 |
| `test_corner_stabilizer.cpp` | 新增 3 例：死区冻结低频摆动；真实运动解除保持；旋转触发绕过保持 |
| `read.md` | 增加"验证时相机必须固定"的说明 |

预览/识别链/解算器均未改动；灰框仍是同帧原始检测，绿框是滤波后实际送 PnP 的四角。

## 3. 验证

- 构建 `armor_detector`、`armor_solver` 通过。
- 检测包 **19/19 CTest 通过**（含新增 3 例），解算包 **7/7 CTest 通过**。
- 启动冒烟：读回 `filter_tau_static_ms=400.0`、`filter_hold_px=1.0`、`preview_refine_used_corners=false`；
  日志 `Stabilization: corner gate on, corner filter on, PnP continuity on; suspect policy skip; raw corner overlay on; preview refine off`。
- 识别链保护文件 29/29 哈希一致。

## 4. 下一步验证（需要固定相机）

1. **相机固定在桌面/三脚架或装回云台**，目标静止约 3m；
2. 录 10 秒 + 同时运行 `python3 scripts/aim_record_stabilization.py --seconds 10`；
3. 把新的 `log/stabilization_*.csv` 发我。判定标准：
   - `used` 四角/角度 std 应明显小于 `raw`（死区+400ms 应显著抑制低频摆动）；
   - 帧间 `lag_px` 不应持续接近死区/对角线上限；
   - 快速移动时 `alpha` 应回升、`used` 能跟上。
4. 可选 A/B：`corner_filter_enabled=false` 重启再录一次。

## 5. 限制

- 若相机继续手持，预览必然随画面晃动，那是真实运动，不属于识别抖动，不能作为滤波验收。
- 若固定相机后仍有可见抖动，下一档激进选项：`filter_hold_px` 提到 1.5~2.0、继续加大 `tau_static`，或对 PnP 姿态做低频稳定（需另行评估控制滞后）。
