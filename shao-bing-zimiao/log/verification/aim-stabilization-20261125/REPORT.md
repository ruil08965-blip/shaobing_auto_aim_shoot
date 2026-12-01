# 2026-11-25 自瞄稳定化阶段0：审计补全、基线与保护工具

## 1. 目标与边界

- 目标（任务书 v3 阶段0）：补全识别链路事实与流程图映射，建立 L0 基线采集方法、识别链保护哈希和离线回放工具，为阶段1-5 的 A/B 与回滚提供依据。
- 边界：**识别链与控制链零改动**。颜色分割、连通域、`minAreaRect` 四角、LeNet、轮廓过滤、二维选择、PnP/BA、模型与相机标定、三维 EKF 与云台解算均未修改；`protected-sha256.json` 校验 29 个保护文件全部一致。

## 2. 本阶段实现

| 文件 | 类型 | 内容 |
|---|---|---|
| `scripts/aim_baseline.py` | 新增 | 只读基线采集：订阅 armors/target/cmd/debug_tracking/timing，按原图时间戳汇总视线角、指令首差、指令年龄、跟踪残差与阶段耗时；`--check` 话题自检；输出 `summary.json` |
| `scripts/protected_hashes.py` | 新增 | 识别链保护文件 sha256 生成/校验（29 个文件），生成 `protected-sha256.json`，`verify` 失败返回非零 |
| `armor_detector/test/test_offline_frames.cpp` | 新增 | 手动离线帧回放：`AIM_REPLAY_DIR` 指向图片目录时用生产参数（彩色分割 + `lenet_led.onnx` + 0.75 门限）逐帧检测，输出 `replay-corner-samples.csv` 与 `replay-summary.json`（四角均值/标准差、帧间位移、帧数与检出率）；未设置环境变量时 CTest 自动跳过 |
| `armor_detector/CMakeLists.txt` | 修改 | 仅新增 `test_offline_frames` 测试目标（TIMEOUT 120），其余条目不变 |
| `docs/aim_latency_baseline.md` | 新增 | L0 采集环境、话题字段、场景表、基线表（待实机填写）、新增阶段计时预算与口径限制 |
| `docs/aim_chain_audit.md` | 增补 | 四点与位姿真实来源、流程图节点↔代码映射、"四方向"三处来源、11-24 在线四角实验与 11-25 回退、稳定化边界、G1/G2/L0 缺口、阶段0 产物 |
| `README.md` / `read.md` / `CHANGELOG.md` | 同步 | 新增文档入口；read.md 增加 6.3.1 基线采集/离线回放/哈希校验命令；CHANGELOG 记录本轮 |

## 3. 构建与测试

环境：本机 Ubuntu 22.04 / ROS 2 Humble，系统 OpenCV 4.5.4，构建脚本 `scripts/build_auto_aim.bash`。

```bash
cd "/home/z/桌面/shaobing/shao-bing-zimiao"
AUTO_AIM_BUILD_TESTING=ON bash scripts/build_auto_aim.bash --packages-select armor_detector
source scripts/env_auto_aim.bash
ctest --test-dir build/armor_detector --output-on-failure
```

- 构建：`armor_detector` 通过（日志 `build-armor-detector.log`）。
- CTest：**15/15 全部通过**（含 `test_offline_frames`，无 `AIM_REPLAY_DIR` 时按设计跳过；cppcheck、xmllint、clang_format 均通过）。日志 `ctest.log`。
- 脚本语法：`python3 -m py_compile scripts/aim_baseline.py scripts/protected_hashes.py` 通过。
- 保护哈希：29 个识别链文件生成并校验一致（`protected-sha256.json`）。

## 4. 冒烟验证（仅工具链路，不代表基线）

- 用仓库内 `JF_vision/rm_auto_aim/armor_detector/docs` 的 20 张文档图片运行离线回放：
  - `AIM_REPLAY_COLOR=0`（红）：20 帧可读、2 帧有检测、四角统计与 CSV 正常输出（`offline-replay-smoke-red.json`）。
  - `AIM_REPLAY_COLOR=1`（蓝）：20 帧可读、0 帧检出（该批照片为白色/红色字样，符合预期）。
- 结论：图片→Detector→四角统计→CSV/JSON 的链路可用。**这不是真实相机基线**。

## 5. 限制与未验证项

- 本机当前无相机输入，静止/慢转/快转的 L0 基线数值未采集；`docs/aim_latency_baseline.md` 中的表需在实机运行 `scripts/aim_baseline.py` 后填写。
- 离线回放冒烟使用文档照片，分辨率与内容不是 1440×1080 实景帧，不能作为抖动或延迟验收数据。
- 本阶段未引入任何门控/滤波/保护逻辑，因此 G1/G2 尚无效果数据。

## 6. 回滚

- 改动前备份：`before-stage0.tar.gz`（含 `CHANGELOG.md`、`read.md`、`README.md`、`docs/aim_chain_audit.md`、`armor_detector/CMakeLists.txt` 原版本）及 `backup/start-sha256.txt`。
- 回滚：删除本阶段新增的 4 个文件（两个脚本、`test_offline_frames.cpp`、`docs/aim_latency_baseline.md`），用备份恢复上述 5 个文件即可；识别链未改动，无需回滚代码。
- 验证方式：`python3 scripts/protected_hashes.py verify --file protected-sha256.json` 应通过；随后重新构建即可。

## 7. 下一步（阶段1）

- 新增 `corner_gate.hpp/.cpp`（单帧几何 + 按轨时序/单角离群，VALID/SUSPECT/INVALID）与 PnP 后位姿连续性过滤（新模块），只在 `armor_detector_node` 编排层挂接；`SUSPECT` 默认跳过测量、交下游短时预测。
- 识别链仍零改动；新增 `DebugStabilization` 话题与 `gate_ms`/`pnp_guard_ms` 计时标签；开关全关时行为与当前一致。
