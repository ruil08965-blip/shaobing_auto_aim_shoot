# 本地修改与验证日志

本文件记录当前工作区的本地修改。运行步骤统一在 [read.md](read.md)，代码结构统一在 [README.md](README.md)。下面区分已经执行的检查、旧文档记录的历史结果，以及尚待复核的分析，不把上游版本发布或历史硬件测试写成本轮成果。

## 2026-12-22：`armor_solver` 开火建议 `fire_advice` 重构（装甲板转出即停、转正即连发）

- **背景**：需求为“装甲板出现并瞄准后连发，一直跟到该板转过去就停”。原 `fire_advice` 存在 4 个缺陷：在叠加 `angle_offset` / `controller_delay` 之前判定（填偏置后永远不开火）；无装甲板侧角门控（板子转成侧面仍建议开火）；`0.160 m` 窗口偏窄且无滞回（移动靶临界处锯齿断火）；限速/首帧限幅截断时未联动停火。
- **改动**：
  - `JF_vision/rm_auto_aim/armor_solver/{include/armor_solver/armor_solver.hpp,src/armor_solver.cpp}`：
    - `isOnTarget()` 移到弹道补偿 + `angle_offset` 之后，用真实云台角对比最终目标角（非低通滞后值）；
    - 新增 `solver.max_fire_armor_angle_deg`（默认 `60°`）：选中装甲板法向与视线夹角超限时 `fire_advice=false`，但 `distance>0` 保持云台继续追踪；
    - 新增 `solver.fire_hysteresis_scale`（默认 `1.25`）：未开火时 1.0 倍窗口严格入窗，已开火时 1.25 倍窗口保持；
    - Yaw 软限位、首帧捕获限幅、单步角速度限幅任一触发即强制停火；`set_interrupted()` / 新增 `resetFireAdvice()` 清零滞回记忆；
    - `shooting_range_width/height`、两项新参数支持在线动态调参并做合法性校验。
  - `src/armor_solver_node.cpp`：`TEMP_LOST` 纯预测期停火时同步 `resetFireAdvice()`。
  - `JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml`：`shooting_range_width/height: 0.160 → 0.320`，新增 `max_fire_armor_angle_deg: 60.0`、`fire_hysteresis_scale: 1.25`；同步将 `max_armor_distance: 10.0 → 12.0` 并将 `angle_offset` 分段表扩展至 `12.0 m`（24 段），与 `armor_detector_params.yaml` 的 `pose.max_distance_m: 10.0 → 12.0` 及下位机文档 `12.0 m` 有效射程统一对齐。曝光、识别阈值、弹道模型（`resistance`/`gravity`/`bullet_speed`）均未改动。
  - `test/test_solver_wrap.cpp`：新增 4 组用例（偏置后开火、侧角超限停火但继续追踪、滞回严进稳连与复位、限速截断停火）。
- **验证**：
  - `-Wall -Werror -O3` 编译通过；`armor_solver` 8/8 测试项（4 组 gtest + cppcheck/clang_format/lint_cmake/xmllint）共 70 项用例 0 失败；
  - `scripts/check_virtual_launch.py` 通过（`"passed": true`）；
  - 真实 `armor_solver_node` 闭环转靶仿真（3 m、4 rad/s、云台一阶滞后 20 ms，起始偏 30°）：甩枪阶段误差 >5° 时 0 次开火；旋转全程 `distance>0` 追踪 100%；正对（<45°）帧开火 85%，未开火帧中 81% 为换板甩枪误差 >3°，其余为换板瞬间 1~2 帧（≈10 ms）切换；目标消失 150 ms 后 0 次开火。
- **注意**：当前下位机 `gimbal_cmd.c` 仍以 `distance>0` 直接开火、忽略 `fire_advice`，需按配套下位机修改文档改完后本次上位机改动才会体现为“对准才打、转走即停”。

## 2026-12-22：优化移动靶连续检出与开火稳定性（零新增延迟，纯 YAML 调优）

- **背景与实车日志定位**：
  - 2026-12-21 `21:35 ~ 21:41` 实车日志（`component_container_mt_8692`、378 s）显示相机 `225 ~ 234 FPS`、端到端识别帧龄 `5.4 ~ 6.6 ms` 均正常，但移动靶 189 个窗口中有 160 个 `pnp_ms` 均值仅 `0.01 ~ 0.05 ms`（约 55%~80% 空帧），且 `armor_solver` 出现 `State wrong!`；
  - 叠加此前 `hold_on_temp_lost: true` 单帧漏检即发 `distance=-1` 与下位机 `gimbal_cmd.c` 零保持急刹拨弹盘，导致云台跟随但 M2006 拨弹盘频繁启停打不出弹；`tracking_thres: 2` 需连续 4 帧零漏检才锁入 `TRACKING`，在断帧率高时仅能偶尔开火。
- **改动（全部为 YAML 参数，零 C++ 改动、无需编译）**：
  - `JF_vision/rm_bringup/config/node_params/camera_driver_params.yaml`：保持 `exposure_time: 4000.0`、`gain: 2.0` 不动，并加注硬约束（调低至 `2500 us` 会与 LED 靶板扫描刷新率拍频产生黑纹导致无法识别）；
  - `JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml`：`classifier_threshold: 0.82 → 0.75`（后级保留 `led_physical_check_enabled: true` 物理把关），保持 `stabilization.suspect_policy: "skip"` 拦飞点并适度放宽移动形变容差 `gate_max_edge_change_ratio: 0.25 → 0.40`、`gate_max_area_change_ratio: 0.35 → 0.55`；
  - `JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml`：`tracker.tracking_thres: 2 → 1`（3 帧即锁入）、`tracker.hold_on_temp_lost: true → false`、`tracker.lost_time_thres: 0.20 → 0.10`（≤100 ms 短丢不断火，真消失 100 ms 立刻停火刹停防甩飞）、`tracker.nis_threshold: 20.0 → 35.0`；
  - `read.md`：保留 `4000.0 / 2.0` 默认提示并补充勿调低曝光以免 LED 黑纹的提醒。
- **验证**：
  - YAML 解析、类型与 `install/` symlink-install 一致性校验全通过；
  - `scripts/check_virtual_launch.py` 通过（`"passed": true`）；
  - 隔离域 `ROS_DOMAIN_ID=195` 实机节点闭环测试：9 项运行参数全部实载无误；模拟 `1.5 m/s` 移动靶第 3 帧起锁，37.5% 占空比（50 ms 反复断帧）期间 `120/120` 包维持 `distance > 0`（0 次误停火、0 次 NIS 误拒），目标真消失后 `~0.10 s`（实测 `0.078 s`）立刻停火刹停（150 ms 后 0 包盲打），重现后第 3 帧秒速重锁。

## 2026-12-21：优化 `read.md` 本机路径兜底与 `Ctrl+C` 一键完整清场（防二次启动降帧）

- **背景与问题**：
  - 此前 `read.md` 的 `trap` 仅结束 `view_image.py`，在连续按 `Ctrl+C`、节点退出慢或终端关闭时容易遗留后台 ROS 节点及 `/dev/shm/fastrtps_*` 共享内存段（实测曾残留 55 个 FastDDS 共享内存文件），导致二次启动卡顿或帧率下降；
  - 此前命令仅写 `git rev-parse --show-toplevel`，在系统默认终端（`~` 目录）直接粘贴会报错；`/armor_solver/cmd_gimbal` 查看命令未显式指定 `--qos-profile sensor_data`。
- **改动**：
  - `read.md`：
    - 全部一键启动与工具命令改为优先 `git rev-parse --show-toplevel`、不在仓库内时自动回退到 `$HOME/桌面/shaobing_auto_aim_shoot-zi_mizo`；
    - 虚拟云台、真实云台（含无预览版本）与单开相机命令统一接入完整 `cleanup` 钩子（捕获 `EXIT INT TERM HUP`）：先向预览与全部自瞄节点发 `SIGTERM` 让海康相机优雅执行 `MV_CC_StopGrabbing / MV_CC_CloseDevice` 释放 USB 3.0 占用，最多等待 `2 s`，超时残留则 `SIGKILL` 强杀，并在确认零 ROS 进程后清理 `/dev/shm/fastrtps_*` 与 `/dev/shm/sem.fastrtps_*`；
    - 第 4 节 `/armor_solver/cmd_gimbal` 补齐 `--qos-profile sensor_data`；第 2 节补充串口号排查与禁用 `bringup.launch.py` 提醒；第 6 节新增“紧急兜底强清”一键命令。
- **验证**：交互式 PTY 连续 3 轮（分别从 `~`、仓库根目录、`shao-bing-zimiao` 启动，覆盖单次 `Ctrl+C` 与 150 ms 连按两次 `Ctrl+C`）全部通过，每次退出耗时 `1.09 ~ 1.10 s`，残留进程 `0`、残留 `/dev/shm/fastrtps_*` `0`；未修改任何 C++/Python/launch/YAML 文件。

## 2026-12-08：精简重写 `read.md` 自瞄一键启动手册

- **改动**：按用户要求重写 `read.md`，删除尚未完成的导航/雷达/底盘/行为树启动章节及过时诊断示例（同步修正原 `exposure_time 1500.0 / gain 8.0` 误导示例与断行表格），将虚拟云台自瞄、真实云台自瞄与 `/armor_detector/result_img` 识别框预览（以及单开相机 + `/image_raw` 预览）整合为单终端一键启动命令，并实测验证 `Ctrl+C` 干净退出零残留；保留无预览纯自瞄备选命令与 `README.md` 引用锚点，未改动任何代码或配置。

## 2026-12-08：启用 `armor_solver` 实弹分段人工偏置 `solver.angle_offset`

- **背景与目标**：为方便实弹校枪直接修正残余机械安装俯仰差、下位机 Pitch PD 重力下垂静差与弹丸下旋，取消注释并按 `ManualCompensator` 严格 6 列格式启用全覆盖分段模板。
- **改动**：
  - `JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml`：启用 `solver.angle_offset`，按每 `0.5 m` 一个区间细分为 `0.0 ~ 10.0 m` 共 20 段无重叠水平距离区间（高度差 `-2.0 ~ 2.0 m`），初始 `pitch/yaw` 偏置均保持 `0.0 0.0`（零行为变动，按实弹落点直接填度数并重启自瞄即可生效）。
- **验证**：`scripts/check_virtual_launch.py` 通过（`"passed": true`），启动日志无 `Manual compensator update failed!` 告警。

## 2026-12-06：按实车 `哨兵总装.STEP` 三维图纸精准标定相机 TF 外参（`odom2camera`）

- **三维图纸实测（`/media/z/UBUNTU 22_0/哨兵总装.STEP`，479,356 实体）**：
  - Yaw 轴承中心轴与 Pitch 轴承中心轴精准相交（异面距 `0.002 mm`），以该旋转轴交点为 `aim_link` 原点（`+X` 沿发射面朝前、`+Y` 朝左、`+Z` 朝上）；
  - 相机机身位于 `X = +150.0 ~ +180.9 mm`、镜头位于 `X = +180.9 ~ +218.9 mm`（光心约 **`+195 mm`**，此前填的 `0.128 m` 偏后约 `67 mm`）；
  - 相机镜头圆柱轴线为 `Y = 0.00 mm`、`Z = +40.74 mm`（炮口测速模块通道中心 `Z = +0.24 mm`，摩擦轮上下安装板中间面 `Z = +2.24 mm`），镜头轴线与摩擦轮发射面夹角为 `pitch = 0.0000°`、`yaw = 0.0000°`；
  - 整车高度备忘：全向轮实测半径 `76.04 mm`，`aim_link` 离地 `362.55 mm`、离底盘中心板 `308.10 mm`（该总装未包含 `mid360` 雷达实体）。
- **改动**：
  - `JF_vision/rm_bringup/config/launch_params.yaml`：`odom2camera.xyz` 由 `"0.128 0.0  0.04036"` 更新为 **`"0.195 0.0  0.0407"`**（`rpy` 保持 `"0.0  0.0  0.0"`）。
  - `JF_vision/rm_robot_description/urdf/auto_aim.urdf.xacro`：同步更新默认参数 `xyz` 为 `"0.195 0.0 0.0407"`。
- **验证**：`xacro` 展开确认 `camera_joint` 原点为 `0.195 0.0 0.0407`，`scripts/check_virtual_launch.py` 通过（`"passed": true`）。

## 2026-12-05：`armor_solver` 视觉帧到达零等待直发 + `6 ms` 防双包门限 + `LowPassFilter` 真实 `dt` 折算

- **背景与目标**：此前 `armorsCallback` 更新完 EKF 与 `armor_target_` 后仅写入内存，须等待下一次异步 `4 ms`（`250 Hz`）定时器回调才解算下发 `/armor_solver/cmd_gimbal`，在 `~215 Hz` 相机流下给每帧引入 `0 ~ 4 ms`（平均 `2 ms`）纯排队等待延迟。
- **核心改动（零串口双包负担、零低通手感变化、支持动态开关）**：
  - `JF_vision/rm_auto_aim/armor_solver/{include/armor_solver/armor_solver_node.hpp,src/armor_solver_node.cpp}` & `JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml`：
    - 抽离共用函数 `publishGimbalControl(bool from_measurement)`，新增动态可调参数 `solver.immediate_solve_on_measurement: true`：`armorsCallback` 更新 `armor_target_` 后立即解算并发布 `/armor_solver/cmd_gimbal`（砍掉 `0 ~ 4 ms` 排队延迟，同时仅在 RViz 订阅时发布调试 `MarkerArray`）；
    - `4 ms` 定时器 `timerCallback` 保留全部断流超时检查（超时当拍立即刹停不延迟），并对距上次视觉直发不足 `6.0 ms` 的节拍做静默跳过，避免 `4.65 ms` 相机流与 `4.0 ms` 定时器叠加出 `0.65 ms` 贴脸双连发；一旦降帧、掉帧或断流超过 `6.0 ms`，`250 Hz` 定时器无缝接管外推与刹停。
  - `JF_vision/rm_auto_aim/armor_solver/{include/armor_solver/low_pass_filter.hpp,src/armor_solver.cpp}`：
    - `LowPassFilter::update` 支持传入真实 `cmd_dt`，按原 `250 Hz`（`4 ms`）时间常数自动折算等效权重 $\alpha_{\text{eff}} = 1 - (1 - \alpha)^{\Delta t / 0.004}$；在 `4 ms` 与异常/同戳 `dt` 下与原版逐位等价，在不同帧率或偶发短间隔下保持物理低通平滑度完全不变。
  - `JF_vision/rm_auto_aim/armor_solver/test/{test_solver_wrap.cpp,test_small_armor_input.cpp}`：新增 `DtAwareScalingPreservesPhysicalTimeConstantAcrossRates`（验证 `250 / 500 / 1000 Hz` 阶跃响应完全一致）与 `ImmediateSolvePublishesOnFrameArrivalWithoutDoubleBurstAndFallsBack`（验证 `~215 Hz` 直发不双连发、断流后定时器无缝接管刹停及动态热调开关）。
- **验证**：`armor_solver` 编译通过，`armor_solver` CTest **8/8 通过**（含 `clang_format`、`cppcheck`、`lint_cmake`、`xmllint`），`armor_detector` CTest **19/19 通过**，`scripts/check_virtual_launch.py` 通过（`"passed": true`）。

## 2026-12-05：CornerStabilizer 3D 偏航透视缩宽/展宽快速形状跟随（零静态抖动、零新增延迟）

- **背景与目标**：`CornerStabilizer` 原先仅用中心速度与 2D 相似变换（平面 roll 角速度 + 同比例缩放率）触发快速通道；当竖长条 LED 数字靶（`1/3/7`）绕竖直轴做 3D 偏航转动且中心像素位移不大时，高度不变、仅宽度按 $\cos\theta$ 收缩/展开，2D 旋转角为 `0` 且整体缩放率被竖长高宽比稀释 `5~16` 倍，导致形状通道滞留在 `55 ms` 慢滤波上。
- **核心改动（仅作用于形状通道、不影响静态窄靶稳态）**：
  - `JF_vision/rm_auto_aim/armor_detector/{include/armor_detector/corner_stabilizer.hpp,src/corner_stabilizer.cpp,src/armor_detector_node.cpp}` & `JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml`：
    - 新增 `filter_aspect_ref_per_s: 1.5`（`CornerStabilizerOptions::aspect_ref_per_s`，设为 `0.0` 可一键关闭）：基于相邻原始观测的对数宽高比变化率 $\frac{d}{dt}\ln(w/h)$（避免用滤波后宽度做差分把单像素残差重复累加），经同一 `motion_filter_tau_ms: 100.0` 有符号低通与 `35%` 死区门限（`[0.525, 1.5] /s`）生成 `aspect_blend`；
    - **仅将 `aspect_blend` 并入形状通道 `tau_shape_ms`**（不扰动中心通道 `tau_center_ms`），使原地/慢速/大侧角 3D 偏航转板平滑切入 `4 ms` 快通道，同时远距离窄数字 `1` 静态 `±0.8 px` 边缘呼吸完全落入低通抵消与死区内，保持 `55 ms` 静态平滑不退化。
  - `JF_vision/rm_auto_aim/armor_detector/test/test_corner_stabilizer.cpp`：新增 `YawForeshorteningTriggersFastShapeFollowingWithoutStaticNarrowJitter`，同时验证原地 `15°→68°` 3D 偏航缩宽滞后下降 `> 55%`（`< 2.5 px`）与远距窄数字 `1` 静态呼吸噪声压制（`< 35%` 原始标准差）。
- **验证**：`armor_detector` 编译通过，`armor_detector` CTest **19/19 通过**（含 `clang_format`、`cppcheck`、`xmllint`），`armor_solver` CTest **8/8 通过**，`scripts/check_virtual_launch.py` 通过（`"passed": true`）。

## 2026-12-01：恢复 360° 全向锁敌 + 丢失瞬间原地刹停（彻底消除切板/失锁甩飞）

- **背景与目标**：固定 `[-45°, +45°]` 绝对限位会阻挡 90° 等侧向真实目标锁定；用户明确需要**不影响 360° 任意方向识别锁敌，同时在目标丢失瞬间原地刹停，不沿预测速度向一侧甩飞**。
- **核心改动（零新增追瞄延迟、不改电控即刻生效）**：
  - `JF_vision/rm_auto_aim/armor_solver/{include/armor_solver/armor_solver_node.hpp,src/armor_solver_node.cpp}`：
    - 新增 `tracker.hold_on_temp_lost` 参数（支持 `ros2 param set` 运行时热调；代码默认 `false` 保历史单测兼容，生产 YAML 开启 `true`）：当进入 `TEMP_LOST` 丢失瞬间，250 Hz 控制循环在 `<= 4 ms` 内直接下发当前真实姿态保持（`distance = -1.0, fire_advice = false`）并调用 `solver_->set_interrupted()` 原地刹停，彻底杜绝失锁滑行甩飞，同时保留内部短时重锁窗口以便目标闪回秒速接上；
    - 顺带修复 `armorsCallback` 中目标退出 `tracking` 时若 `4 ms` 定时器尚未跑过导致旧滤波状态残留的时序边界：在 `!target.tracking` 时立即调用 `solver_->set_interrupted()`，确保跨大角度重锁首帧一步直达。
  - `JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml` & `RoboRTS-Base/roborts_base/config/base.yaml`：
    - 关闭固定 `[-45°, +45°]` 绝对限位（`yaw_limit_enabled: false`），恢复 360° 全向任意角度锁敌（可配置限位代码仍保留以便按需开启）；
    - 开启 `tracker.hold_on_temp_lost: true`，收紧 `tracker.lost_time_thres: 0.35 → 0.20`、`tracker.max_linear_velocity: 6.0 → 3.5`（贴合实车移速、压制板侧转离开前的假平动速度并加速下一块板重锁）；
    - 实弹射击启用弹道重力下坠补偿：`solver.gravity: 0.0 → 9.8`。
  - `JF_vision/rm_auto_aim/armor_solver/test/test_small_armor_input.cpp`：扩展 `HoldsGimbalAttitudeOnLostAndSuppressesFireDuringTempLost`，验证 `+90°` 全向正常锁敌、丢失瞬间立刻 `distance < 0 / fire_advice = false` 保持 `+90°` 不甩飞，以及目标闪回无缝恢复追踪。
- **验证**：`armor_solver` 编译通过，`armor_solver` CTest **8/8 通过**，`armor_detector` CTest **19/19 通过**，`scripts/check_virtual_launch.py` 通过（`"passed": true`）。

## 2026-11-30：Yaw 轴 ±45° 双重可配置限位（防止旋转靶车切板/外推转飞）

- **背景与原因**：旋转靶车单板快转离视野进入 `TEMP_LOST` 滑行时，EKF 外推叠加原全向 `±180°` 无绝对限位会把云台朝单侧拖飞。
- **核心改动（零新增延迟、可动态热调/一键开关）**：
  - `JF_vision/rm_auto_aim/armor_solver/{include/armor_solver/armor_solver.hpp,src/armor_solver.cpp}` & `JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml`：新增 `solver.yaw_limit_enabled`（代码默认 `false` 保持单测全向兼容，生产 YAML 开启 `true`）、`solver.min_yaw_deg: -45.0`、`solver.max_yaw_deg: 45.0`。在进低通滤波前及限速输出后双重平滑钳位到 `[-45°, +45°]`，超界时同步复位滤波器内部状态、置 `fire_advice = false` 并按限位后角度重算 `yaw_diff`；保留 `max_aim_yaw_error_deg: 90.0` 确保 `-45°` 至 `+45°` 之间跨侧直达不卡顿。
  - `RoboRTS-Base/roborts_base/{include/gimbal.h,src/gimbal.cpp,config/base.yaml}`：串口发送端增加同规格底层硬限位兜底（`yaw_limit_enabled: true`、`min_yaw_deg: -45.0`、`max_yaw_deg: 45.0`，C++14 `std::max`/`std::min`，支持运行时 `ros2 param set` 热调）。
  - `JF_vision/rm_auto_aim/armor_solver/test/test_solver_wrap.cpp`：新增 `YawLimitClampsSpinningOvershootAndSuppressesFireAtBoundary` 覆盖区间内直通、正/负超界钳位禁开火、动态参数合法性校验及关闭限位恢复全向。
- **验证**：`armor_solver` 与 `roborts_base` 编译通过，`armor_solver` CTest **8/8 通过**，`armor_detector` CTest **19/19 通过**，`scripts/check_virtual_launch.py` 通过（`"passed": true`）。

## 2026-11-30：保曝光防频闪前提下的背景误检治理（分类后轻量 LED 物理复核，零新增延迟）

- **约束与根因**：
  - 现场 LED 点阵屏存在 PWM/动态扫描刷新，曝光时间不能盲目压低（保持 `exposure_time: 5000.0`、`gain: 2.0` 不动）；实车截图抽测显示 2.5m 真蓝色 LED `3` 蓝通道中位数 `186~202`、边缘 `161~173`，且 `color_difference_min` 拉高至 `36` 会在部分实拍帧切弱 LED 笔画导致漏检，因此保持 `digit.value_min: 158`、`digit.color_difference_min: 25` 原始分割不变。
  - 背景误检根因在于 LeNet 仅接收拉伸后的 `20×28` 二值掩码，任何偏蓝/偏红长条反光都会以高置信度撞脸 `1/3/7`，且原流程未校验数字周围 `160×160 mm` 黑色底板与核心色纯度。
- **核心改动（零新增延迟、零干扰其他功能）**：
  - `JF_vision/rm_auto_aim/armor_detector/{include/armor_detector/armor_detector.hpp,src/armor_detector.cpp,src/angle_rescue.cpp,src/armor_detector_node.cpp}`：
    - 新增 `Detector::passesLedPhysicalCheck()`，**仅对通过 LeNet 分类的 1~3 个候选**执行固定点数稀疏指针采样（核心 ≤128 点 + 沿 `160×160 mm` 面板左右黑底边距的 24 点，栈上定长数组零堆分配，覆盖主路径与 `angle_rescue`）：
      1. 核心色纯度校验：`led_core_diff_p75_min: 55`（实测真 LED 核心 P75 色差 `100~121`，拦弱反光且不削轮廓）；
      2. 黑底面板外环校验：`led_border_v_median_max: 115`（实测真 LED 左右面板中位亮度 `16~20`，拦亮屏/白墙/日光灯）；
      3. 相对对比度校验：`led_min_contrast: 55`（核心 P75 亮度减去面板中位亮度，拦大面积同色亮块/蓝红海报/灯带）。
    - `DigitParams` 默认 `led_physical_check_enabled: false` 保证所有历史单测与白底模式 100% 兼容；ROS 节点与生产 YAML 启用，并支持 `ros2 param set` 运行时热调。
  - `JF_vision/rm_bringup/config/node_params/armor_detector_params.yaml`：开启 `led_physical_check_enabled: true`（`55/115/55`），温和收紧 `classifier_threshold: 0.75 → 0.82`、`pose.max_distance_m: 15.0 → 10.0`（与 `armor_solver` 的 `max_armor_distance: 10.0` 对齐）；**未改动**曝光、增益、多帧确认、跟踪、EKF 或串口配置。
  - `JF_vision/rm_auto_aim/armor_detector/test/test_detector.cpp`：新增 2 组专项单测覆盖黑底蓝/红真目标通过、亮屏/弱反光/低对比度背景拦截及参数范围校验。
- **验证**：`armor_detector` 增量构建通过，CTest **19/19 通过**（含 `cppcheck`/`xmllint`/`clang_format`），`armor_solver` CTest **8/8 通过**，`scripts/check_virtual_launch.py` 通过（`"passed": true`）；实车历史帧回放 6/6 有目标帧 100% 召回（置信度 `98.9%~100%`），平均单帧耗时对比旧版持平（`2.55 ms` vs `2.55 ms`）。

## 2026-11-29：Pitch 轴全链路延迟诊断与 EKF 竖直跟手度优化（砍掉约 335 ms 软件滞后）

- **全链路延迟拆解（基于 `16:42` 运行日志与实车串口记录）**：
  - 相机取流转码 `~5.5 ms`、识别+滤波+PnP `4.9 ms`（`result_frame_age = 11.3 ms`，`replaced = 0`）、输出低通 `~7.4 ms`、电控 Pitch PID 机电跟随滞后仅 `~30 ms`（最大转速 `242°/s`，外环 `P=28` + 前馈 `k_iff=200` 力道充足）。
  - 定位 Pitch 慢的真凶：前一晚为防冲顶将 `ekf.sigma2_q_z` 压至 `0.01`（叠加 `r_z: 9e-4`），使 `z` 轴稳态卡尔曼位置增益跌至 `1.49%/帧`，阶跃 50%/90% 响应耗时达 `170 / 440 ms`（比 Yaw 的 `33 / 66 ms` 慢约 `374 ms`）。
- **参数解耦优化（`JF_vision/rm_bringup/config/node_params/armor_solver_params.yaml`，免重编）**：
  - `ekf.sigma2_q_z` 由 `0.01` 调为 **`8.0`**、`ekf.r_z` 由 `9e-4` 对齐为 **`4e-4`**，恢复 `z` 轴位置快速跟手（阶跃 50%/90% 响应降至 **`38 / 104 ms`**，省去约 `335 ms` 滞后）；
  - `tracker.max_z_velocity` 设为 **`0.40`**（`0.15 → 0.40 m/s`），保证上下移动目标跟手的同时，将 `TEMP_LOST`（`0.35 s`）最大竖直盲推限制在 `14 cm` 内，继续杜绝 `+2.25 m/s` 飞天冲顶。

## 2026-11-28：下位机固件全面适配（仅改上位机）、Pitch 收发零点闭环对齐、90° 宽限位与防突转 180° / 延迟根治

- **对接下位机 `sentry_2025_down_platform` 全面适配（仅改上位机，不动电控源码）**：
  - 核查电控源码（`chassis_app.c`、`gimbal_cmd.c`、`gimbal_task.c`、`gimbal.c`）：下位机每 `8 ms`（`125 Hz`）推送 `0x0301`（其中 `pitch_gyro_angle` 实为编码器角 `pitch_ecd_angle * 10`，`yaw_gyro_angle` 为 BMI088 航姿角 `[-180°, 180°]`）；接收 `0x0306` 时 Pitch 固定走 `ENCODER_MODE` 并执行 `gimbal_set_pitch_angle(p_gimbal, -p_cmd->pitch / 10.0f)`，且仅在 `distance > 0` 时更新云台角并置开火态。
  - **Pitch 收发双向零点闭环对齐、相机外参修正与 EKF 竖直假速度抑制（彻底解决“识别冲顶/俯底”）**：
    - 实车 `/recive_angle_` 实测 `下底 = 0.0°`、`物理水平 = -22.5°`、`上顶 = -49.3°`（抬头变负，可用上仰行程 `26.8°`），在线逐帧记录（`log/manual/pitch_trace.csv`）证实稳态跟瞄下 `pitch_zero_offset_deg: -22.5` + `pitch_cmd_offset_deg: 22.5` 精度达 `< 0.8°`（靶心误差 `1.2 cm`）。
    - 修正相机高度外参：`JF_vision/rm_bringup/config/launch_params.yaml` 原 `odom2camera.xyz` 误填为 `"0.128 0.0 0.23"`（虚高 `230 mm`），按实车机械尺寸（相机在枪管上方 `40.36 mm`）修正为 **`"0.128 0.0 0.04036"`**。
    - 定位并消除动态冲顶根因：`pitch_trace.csv` 捕获到云台 `240°/s` 快抬枪瞬间，因视觉链（曝光转码 `4 ms` + 角点低通 `14 ms`）相对串口反馈滞后，原 `ekf.sigma2_q_z: 12.0` 与 `max_z_velocity: 3.0` 误激出 `v_z = +2.25 m/s` 飞天假速度，在目标出画后继续盲推下发 `+68.6°` 撞死 `-48°` 上限并诱发电控限位震荡。现将 `ekf.sigma2_q_z` 调为 **`0.01`**、`tracker.max_z_velocity` 收紧为 **`0.15`**（水平 `x/y/yaw = 15.0` 保持不变），并将 `base.yaml` 中 `timestamp_offset` 对齐为 **`0.018`**。
  - **Pitch / Yaw 90° 宽角度放行（不加窄限幅）**：`gimbal.cpp` 发送端 `pitch_out_deg` 仅保留 `[-90.0°, +90.0°]` 宽安全边界，`armor_solver.cpp` 仅拦截 `|cmd_pitch| >= 85.0°` 垂直奇点；世界系 `yaw` 保持 `[-180°, +180°)` 全向 360° 自由，单前向相机相对偏角门控 `max_aim_yaw_error_deg` 与重锁首帧捕获步长 `max_acquire_yaw_step_deg` 统一放宽为 **`90.0°`**（90° 以内角度零裁剪一步直达，>90° 后半球异常解直接拦截）。
- **彻底封死突转 180° 的 4 道纯逻辑防线（第 10～12 环节，不动第 1～9 环节）**：
  - `armor_tracker.cpp`：`yawNear()` / `orientationToYaw()` 改用与上游一致的板面法向 `R.col(0)` 水平投影，并增加法向背离原点校验，杜绝大俯仰横滚下 `getRPY()` 翻转把虚拟车中心推向自身云台。
  - `armor_solver.cpp` / `armor_solver_node.cpp` / `armor_solver_params.yaml`：新增水平最小距离门控（`min_xy_distance: 0.15 m`，堵住实车日志 `15:27:23` 过天顶翻转）、单前向相机前半球门控（`max_aim_yaw_error_deg: 90.0°`）、`set_interrupted()` 重锁首帧锚定保护（`max_acquire_yaw_step_deg: 90.0°`）、以及云台 TF 前向轴提取与超 `84°` 保持最后有效 `yaw` 防万向节锁翻转。
  - `roborts_base/src/gimbal.cpp` & `config/base.yaml`：新增可选参数 `unwrap_yaw_to_feedback`（默认 `false`），兼容多圈连续 `yaw_gyro_angle` 跨 `±180°` 场景。
- **上位机跟随延迟根治（省掉约 250～600 ms 滞后）**：
  - `armor_solver_params.yaml`：`ekf.sigma2_q_x/y/yaw` 由过小的 `0.05/0.05/5.0` 调整为匹配实车水平机动的 `15.0/15.0/15.0`（`sigma2_q_z` 保持 `0.01` 防抬头假竖直速度），消除此前数百毫秒 EKF 拖尾；`filter.alpha` 调为 `0.35`（250 Hz 约 `7.4 ms` 滞后）。
  - `roborts_sdk`（`execution.cpp`、`serial_device.cpp`、`protocol.cpp`）：`ExecuteSubscription` 每次排空环形缓冲积压旧包只用最新一帧发布 TF；串口 `VMIN` 改为 `1` 立即唤醒；修复 `Protocol::Take` 中 `memcpy(..., sizeof(message_header))` 在 64 位下多拷 4 字节越界的原厂隐患。
- **同日稍早完成的 10～12 环节基础加固与点阵屏俯仰断弧修复**：
  - 点阵屏俯仰防闪烁：`armor_detector_params.yaml` 调优 `color_seed_ratio: 0.78`、`value_min: 158`、`color_close_kernel: 7`，`armor_detector.cpp` 增加主路径前 8 大候选卫星碎片归并并收紧大横滚混合区间，实拍验证 211～220 FPS、`detect_ms = 2.8～3.3 ms`。
  - 解算与跟踪安全加固：EKF 测量方差改为 3D 距离缩放 + 地板方差 `r_pos_min: 2e-4`、速度物理限幅、`lost_time_thres: 0.35`、开启 `nis_gate_enabled: true`（`20.0`）、修复 `selectBestArmor` `-asin` 折返、修复 `TRACKING_CENTER` 盲打与 `TEMP_LOST` 禁开火、失锁保持当前姿态不回零、修复 `id="7"` 映射崩溃、缓存热路径动态参数。
- **验证**：`armor_solver`、`roborts_base`、`rm_bringup` 编译通过；`armor_solver` 8/8 CTest 全通过，`armor_detector` 19/19 CTest 全通过，`scripts/check_virtual_launch.py` 通过。实车闭环待按新零点上电复测。

## 2026-11-26：精简重写 read.md 运行手册

- 按用户要求删除原运行手册全部内容，重写为最小操作手册：每个终端的环境准备、何时需要编译、只开自瞄（3 个终端）、接真实下位机、只开相机（2 个终端）、颜色/曝光、无相机自检、开启全部功能（自瞄+导航+底盘+行为树，5 个终端）、常用检查命令、方向标签说明与关闭顺序。
- 保留 README 引用的锚点（`#terminal`、`#build`、`#auto-aim`、`#camera`、`#serial`、`#no-hardware`、`#navigation`、`#diagnosis`、`#orientation`、`#color`），启动命令、YAML 与串口/导航配置路径沿用仓库现状；未改动代码、参数和配置。
- 原手册内容可从 `log/verification/aim-stabilization-20261125-stage1/before-stage1.tar.gz` 中的 `read.md` 恢复；README 中 read.md 的职责描述同步改为“最小运行手册”。

## 2026-11-26：预览默认只显示绿框（灰 RAW 框改为诊断开关）

- 用户反馈"前端界面显示的就是很抖"。预览里灰框来自 `stabilized[].raw`（同帧原始检测），本来就会抖，是给开发对比用的；它叠在稳定后的绿框旁边，容易被误认为"前端还在抖"。
- 参数 `stabilization.show_raw_corners` 默认值改为 `false`；需要对比 raw/used 时再改 `true`（绿框始终是滤波后、实际送 PnP 的四角）。预览线程/队列/75FPS 限速、识别链、解算器均未改动。
- 说明：最新 400ms + 死区保持需要重新编译并重启后才生效；此前录屏跑的是 tau=120ms 版本。

## 2026-11-26：阶段3再加强：400ms 静态平滑 + 死区保持（基于实机 CSV）

- 依据：用户提供 10 秒静止 CSV 与录屏，并说明相机已从云台拆下。CSV 实测：原始中心帧间步长 mean≈0.12px、中心 std≈1.3px，`alpha≈0.127`、`lag_px` p50=0、p95=0.23px——识别角点本身已很稳；残差集中在 0.3~1Hz 的低频形状/角度摆动（角点 std 最多≈3.6px、角度 std≈1.3°），120ms EMA 对低频几乎无抑制。相机未装云台时，画面本身的运动也会被当成"抖"，滤波不应抵消真实运动。
- 改动：`filter_tau_static_ms` 120→400；新增 `stabilization.filter_hold_px`（默认 1.0）：无速度/旋转/缩放触发且原始角点相对上次输出最大偏差≤1px 时**冻结输出**，偏差积累后平滑跟上；触发快速跟随时自动绕过死区。
- 测试：新增“死区冻结低频摆动”“真实运动解除保持”“旋转触发绕过保持”3 例。构建通过；检测包 **19 项 CTest 全通过**、解算包 **7 项全通过**；启动冒烟读回 `tau=400`、`hold=1.0`、`preview refine off`；识别链保护哈希 29/29 一致。
- 限制：验证时相机必须固定（桌面/三脚架或装回云台），手持画面晃动不能用滤波消除；死区与时间常数是否足够需按固定相机的再次 CSV 判定。记录见 `log/verification/aim-stabilization-20261126-stage3c/`。

## 2026-11-26：阶段3加强：激进静态平滑、旋转/缩放自适应与预览去重拟合

- 背景：上机反馈“仍然很抖”。核对 18:49 运行日志确认 `Stabilization ... corner filter on`、`filter_ms` 均值≈0.00ms——滤波已生效且开销可忽略，问题在平滑强度与显示层。录屏中目标本身在快速移动/旋转（相邻帧框角度变化数度），且预览端仍对绿框做逐帧“重新找边拟合”（审计文档早指出的第二套坐标），两者都会造成“看起来还在抖”。
- 角点滤波：`filter_tau_static_ms` 35→120（约100fps时 alpha≈0.08），速度阈值 0.25/3.0→0.12/2.0；新增旋转/缩放感知：用相似变换的角速度与尺度变化率（经 100ms 低通）触发快速跟随（`filter_rot_ref_rad_s=1.5`、`filter_scale_ref_per_s=1.0`、`filter_motion_filter_tau_ms=100`），保证原地自转/快速逼近不拖慢。
- 预览：新增 `stabilization.preview_refine_used_corners`（默认 `false`）——取消对绿框的逐帧重新找边拟合，绿框即实际送 PnP 的四角；灰框仍为同帧原始检测。**预览线程/队列/75FPS 限速未改，未新增插值、滞回或旧框保持**。
- 诊断：`StabilizationTarget` 追加 `used_corners[8]`；新增 `scripts/aim_record_stabilization.py`，把逐帧 raw/used 四角、alpha、lag 记录为 CSV，供离线量化。
- 测试：新增“激进静态平滑（std 降幅>50%）”“120°/s 自转触发快速跟随（角度滞后<10°）”；滞后回退用例改为隔离速度/旋转触发后验证。构建 `rm_interfaces`/`armor_detector`/`armor_solver` 通过；检测包 **19 项 CTest 全通过**、解算包 **7 项全通过**；启动冒烟读回 `tau=120`、`rot_ref=1.5`、`preview refine off`；识别链保护哈希一致。
- 限制：尚无静态实机数据，降噪幅度需 CSV 实测确认；若取消显示重拟合后仍抖，则抖动来自原始 minAreaRect 几何，下一步需用户确认是否加“死区保持”或改为中心/尺寸/角度参数化滤波。记录见 `log/verification/aim-stabilization-20261126-stage3b/`。

## 2026-11-26：自瞄稳定化阶段3：低延迟角点滤波与预览双框（识别链未改）

- 新增 `armor_detector/corner_stabilizer.*`：逐帧、真实 dt 的一阶自适应 EMA（`alpha=1-exp(-dt/tau)`，tau 由静止 35ms 到快速 6ms 按"对角线/秒"归一化速度插值）。只对通过角点质量门的 VALID 观测更新状态；不等待未来帧、不做多帧窗口/整图旋转；超时、换目标、Gate 强制放行或滤波偏差超过当前对角线 35% 时回退原始四角并重建状态；滤波后仍检查凸性与面积。
- 节点层：在 Gate-A 与 PnP 之间调用，`pose_armors` 的四角替换为滤波结果（**绿框=实际送 PnP 的四角**）；同一帧原始四角以**灰色 RAW 框**叠加（仅显示，不参与 PnP/控制）；检测计时新增 `filter_ms`；`DebugStabilization`/`StabilizationTarget` 只追加滤波字段（filtered/alpha/lag/reset/fallback）。
- 参数（启动读取，修改后重启）：`stabilization.corner_filter_enabled=true`、`filter_tau_static_ms=35`、`filter_tau_fast_ms=6`、`filter_speed_low/high_diag_per_s=0.25/3.0`、`filter_reset_gap_s=0.25`、`filter_max_lag_ratio=0.35`、`show_raw_corners=true`。
- **约束遵守**：预览线程、队列、75FPS 限速均未改动；未新增任何显示端平滑、插值、滞回或旧框保持，灰框只是同帧原始四角的对照绘制；帧率变化不影响滤波的时间常数语义（用真实 dt）。
- 新增 `test_corner_stabilizer` 9 例：静止噪声降幅（<原始 70%）、2px/帧斜坡滞后 <15px、2000px/s 快速运动 alpha>0.7，以及重置/回退/歧义/换目标/空帧不发历史。
- 构建：`rm_interfaces`、`armor_detector`、`armor_solver` 通过。测试：检测包 **19 项 CTest 全部通过**（既有项无回归），解算包 **7 项全部通过**；无相机启动冒烟读回滤波参数并输出 `Stabilization: corner gate on, corner filter on, PnP continuity on; suspect policy skip; raw corner overlay on`。识别链保护文件 29/29 哈希一致。
- 限制：降噪/滞后指标来自离线单测，未做实机静止/慢转/快转 A/B；tau 与阈值需实机日志校准；被跳过帧仍交下游短时预测。记录见 `log/verification/aim-stabilization-20261126-stage3/`。

## 2026-11-26：自瞄稳定化阶段1：Gate-A 角点质量门与 PnP 位姿连续性（识别链未改）

- 新增 `armor_detector/corner_gate.*`：识别链输出之后的只读质量评估。单帧检查有限数/越界/凸性/自交/最短边/面积/点序；按轨检查单角残差、边长/面积跳变与关联歧义。只有 VALID 且非歧义观测写入历史；SUSPECT/INVALID 不更新历史。
- 新增 `armor_detector/pose_continuity.*`：PnP 之后的位姿连续性门，按 dt 归一化检查位置步长/速度与 yaw 步长/转速上界（±180 环绕安全），拦截物理不可能的跳解；被拒不写入历史、不伪造位姿。
- 节点层挂接（`armor_detector_node`）：在 `detectArmors()` 之后评估门控，按 `suspect_policy` 生成 PnP 输入（默认 `skip`=跳过本帧测量、交下游短时预测；`pass` 仅用于 A/B）；PnP 之后过滤位姿并同步过滤方向标签；预览绿框只画本帧实际进入 PnP 的观测，不画被跳过目标的假框；模式/参数切换时同步重置门控状态。
- 新增只读参数 `stabilization.*`（默认 `corner_gate_enabled=true`、`suspect_policy=skip`、`pnp_continuity_enabled=true`；角点/位姿阈值见 YAML），启动时读取，修改后重启检测器。
- 安全阀（追加）：`stabilization.gate_max_consecutive_rejections` 默认 2——同一目标连续被拒 2 帧后强制放行本帧原始四角并在 commit 时重建轨迹历史，避免阈值把连续帧全部吞掉；`0` 表示对所有时序异常放行（仅统计）。被跳过的原始检测在预览中画灰色框+状态文字，前端视觉不明显掉帧。
- 新增 `StabilizationTarget` / `DebugStabilization` 消息与 `/armor_detector/debug_stabilization` 话题（有订阅者才发布）；检测计时新增 `gate_ms`、`pnp_guard_ms` 标签。
- 构建：`rm_interfaces`、`armor_detector`、`armor_solver` 通过。测试：检测包 **18 项 CTest 全部通过**（新增 `test_corner_gate` 14 例、`test_pose_continuity` 7 例、`test_preview_skipped` 2 例，既有无回归），解算包 **7 项全部通过**；无相机虚拟启动冒烟通过（新参数/新话题加载，日志 `Stabilization stage1: corner gate on, PnP continuity on; suspect policy skip`）。识别链保护文件 29/29 哈希一致。
- 限制：阈值为保守初值，未做实机误拒率、输出保留率与新增耗时验收；被跳过目标当帧无绿框属预期，需实机观察正常快速运动是否受影响。完整记录见 `log/verification/aim-stabilization-20261125-stage1/`。

## 2026-11-25：自瞄稳定化阶段2：NIS 创新门控与 ArmorJump 加固（解算侧）

- 识别链路保持不变（保护哈希校验通过）；只在解算侧新增异常测量门控与换板跳变守卫，默认配置保持原行为。
- `ExtendedKalmanFilter` 新增 `updateGated()`：先计算归一化创新平方 `NIS = νᵀS⁻¹ν`（`S = H P Hᵀ + R`），超阈值或数值无效时不写入状态/协方差并返回 `accepted=false` 与观测到的 NIS；原有 `update()` 未改，另新增只读 `posterior()` 访问器。
- `armor_tracker` 新增 `nis_gate_enabled`（默认 false，先观察）、`nis_threshold`（默认 13.28，4 维测量 χ²99% 起点）、`armor_jump_guard`（默认 true）、`max_armor_jump_yaw`（默认 2.8274 rad≈162°）：NIS 拒绝时按未匹配处理（TEMP_LOST，交既有短时预测），不写速度；ArmorJump 需同时满足位置残差与 yaw 跳变上限才直写状态。
- `TrackerDiagnostics` 追加 `INNOVATION_GATE=13` 原因与 `nis` 字段（未启用/不可用为 -1，绝不 NaN）；`armor_solver_params.yaml` 增加上述四个 `tracker.*` 参数并在启动时校验。
- 新增 `armor_solver/test/test_nis_gate.cpp`（7 个用例）：EKF 门控数值与非法阈值、默认关闭保持原路径、异常测量不污染状态且关闭门控后可恢复、跳变守卫拒绝/允许/可关闭对照。
- 构建：`rm_interfaces`、`rm_utils`、`armor_detector`、`armor_solver` 通过。测试：**解算包 7 项 CTest 全部通过**（含新增 `test_nis_gate`；`test_small_armor_input`、`test_tracking_recovery` 回归通过），**检测包 15 项 CTest 全部通过**（无回归）；识别链保护文件哈希一致。
- 限制：NIS 门控默认关闭，本轮无实机数据；阈值需用实机诊断日志校准后再开启，未测端到端延迟。完整日志、备份与报告见 `log/verification/aim-stabilization-20261125-stage2/`。

## 2026-11-25：自瞄稳定化阶段0：审计补全、基线与保护工具（识别/控制逻辑未改）

- 只新增阶段0工具与文档，不改识别（颜色分割/连通域/minAreaRect 四角/LeNet/二维选择/PnP）与解算、云台链路：`scripts/aim_baseline.py`（只读基线，按原图时间戳汇总装甲板/目标/指令/诊断/计时）、`scripts/protected_hashes.py`（识别链保护文件 sha256 生成/校验）、`armor_detector/test/test_offline_frames.cpp`（手动离线帧回放，`AIM_REPLAY_DIR`；未设置时 CTest 自动跳过）、`docs/aim_latency_baseline.md`（L0 采集方法与验收口径），并增补 `docs/aim_chain_audit.md`（四点链路、流程图节点映射、四方向三处来源、11-24 在线四角实验与 11-25 回退记录、G1/G2/L0 缺口清单）。
- 识别链保护清单覆盖检测/分类/选择/PnP/BA/补救/预览几何、模型与标签、相机标定与采集参数、解算运动模型；本阶段生成并校验哈希，未修改这些文件。
- `armor_detector` 增加 `test_offline_frames` 测试目标（默认跳过），其余 CMake 测试条目不变。
- 构建与测试：`armor_detector` 构建通过；检测包 **15 项 CTest 全部通过**（含新增 `test_offline_frames`，未设置 `AIM_REPLAY_DIR` 时按设计跳过；cppcheck/xmllint/clang_format 均通过）；29 个识别链保护文件哈希一致；离线回放工具在文档照片目录冒烟通过（红模式 20 帧检出 2 帧，蓝模式 0 帧，仅验证工具链路）。完整日志、`summary.json`、`protected-sha256.json` 与 `REPORT.md` 见 `log/verification/aim-stabilization-20261125/`。
- 本阶段只建立基线方法与事实依据；角点门控、低延迟滤波、PnP 连续性、NIS 门控与指令保护在后续阶段实施，均带独立开关，全部关闭时行为与改造前一致。

## 2026-11-24：增加红蓝数字7

- 红蓝共用7的尺寸：板160×160mm，左/右留白30/38mm、上下8mm，字形92×144mm、中心偏左4mm；独立`geometry.digit_7`，检测/PnP默认放行1、3、7。
- LeNet在保留旧九类索引的基础上追加7，共10输出，配套`label_led.txt`；原9类模型及`label.txt`不改。5张7训练、3张低曝光组字形验证、2张极端俯仰/泛光不训练，训练背景新增2个反光负样本。
- 11/11验证字形、17个背景裁剪、红蓝三类检测、混合三类几何及14项CTest通过；虚拟ROS蓝7输出`target_id=7`。7整图6/10正确，3张低曝光漏检、1张极端图误作1；旧1的严重泛光补充10可能误作7。没有实拍蓝7及现场准确率验收。详见[检查记录](log/verification/led-digits-1-3-7-20261124/REPORT.md)。

## 2026-11-24：红蓝数字1、3联合识别与独立几何

- 在原红蓝3基础上新增1，默认检测/PnP白名单均为1、3。两类板160×160mm；1留白左37.9、右70、上下各8mm，字形52.1×144mm，中心偏左16.05mm。3保留72×144mm及偏左6mm。
- `geometry.digit_1`独立配置1，按编号选择PnP、重投影、不确定度及可选BA物点，均发布板中心位姿。1使用独立宽高比下限.145，3保持.20；相机K/D、TF、四点采样、同帧推理、跟踪和后端控制代码保留。
- 联合LeNet保留网络结构、28×28输入和9标签顺序；新增逐掩膜标签，修复训练脚本把实拍样本统一标成3的问题。最终1为5训练/3检查字形，3为7训练/5检查字形，背景76训练，1张留出照片中的17块背景检查，10200个增强输入。补充10张1照片中2张泛光不训练、2张前景不完整仅作整图评估，其余按视角组分为4训练/2检查。
- 8/8字形检查与17个背景四朝向检查通过；检测包14项CTest（164 GTest）、解算包6项CTest（12 GTest）、2项训练数据回归及1/3分别无相机ROS链路通过。12张1整图输出10张；原4张3照片的5个完整目标输出保留。检查包含训练照片，不代表实机准确率。
- 补充08侧视断笔和10强俯仰泛光仍漏检。旧白色专项脚本原样运行因旧字形与LED尺寸不匹配未通过；显式旧尺寸实验恢复首阶段，但后续best-effort精确帧检查仍超时，未计入本轮通过项。未验收实机距离和端到端延迟；详见[本轮记录](log/verification/led-digits-1-3-20261124/REPORT.md)。原模型、改动前LED模型及源码均有备份，重启原程序加载。

## 2026-11-23：160mm红蓝LED板与清晰样本LeNet微调

- 按新尺寸改为160×160mm板；数字区域由留白推算为72×144mm，数字中心比板中心偏左6mm。PnP四物点和解算命中区域改用新尺寸，相机标定继续使用原camera_info.yaml。
- 默认使用彩色分割与lenet_led.onnx，红蓝共用字形模型；现有红/蓝模式切换、0.75分类门限、最多三轨、四点顺序及卡尔曼流程保留。彩色分割抑制绿色干扰，通过当帧亮点支持和点阵连接减少泛光污染。没有增加等帧确认。
- 新增22张照片保留7张清晰独立视角，移除1张近重复与14张泛光/前景不可靠视角。最终7个训练字形、5个检查字形、76个背景裁剪与17个单独检查背景；增强后7800个训练输入。裁剪字形5/5达到门限，检查背景0/17误接收；不代表独立比赛准确率或全背景零误检。未筛选扩充版本出现误接收后已撤回，部署的是最终清晰样本版本。
- 模型结构/输入大小不变；原LeNet、初版LED模型和修改前代码均已备份。训练样本及中间导出从ROS安装资源中排除，训练依赖仅放在隔离环境。三个根目录文档同步更新。
- armor_detector/rm_bringup构建、检测包14项CTest（161个GTest）和无相机虚拟链路通过，得到装甲板、tracking=true及720p结果图；测试进程已退出。原4张照片的预期5个完整数字输出保留。
- 新照片整图大角度/断笔漏检仍存在，重训分类器不等于分割、几何或PnP问题全部修复，未做实机准确率和端到端延迟验收。控制微基准中新分割比旧彩色分割约多0.35ms，CNN单候选4朝向约0.073ms；均不是端到端延迟。详细条件、筛样、局限和备份见[本轮记录](log/verification/led-armor-20261123/REPORT.md)。

## 2026-11-19：0.75分类阈值与同帧大角度补救

- 按用户要求将节点默认值及运行配置的`classifier_threshold`设为0.75；`angle_rescue.enabled=true`只在原检测整帧无有效结果时启用，最多2个候选、最多16张小图共享一次额外推理，不缓存或等待后续帧。
- 复用原LeNet，在20×28数字小图上做带边界/矩质量检查的去剪切。对邻近断笔，在原分割标签中联合最多4个真实片段，最大间隙8像素、局部窗口最长512像素，并重新检查原面积、短边、轴向比例、填充率和语义宽高比。
- 原有成功输出的分类、四角、图像小图和诊断一致性有回归覆盖，普通三框、混合帧、空帧清理、补救上限、ROI原图坐标及无效输入都有检查。补救输出采用实际原图前景的minAreaRect和语义循环角点顺序，原二维卡尔曼/后端、标定、PnP和绘制文件由哈希核对。
- 当前仍用原模型权重，尚未训练专门的大角度模型；原流程已有结果时不补其余失败候选，全部漏检时当前预算最多补救2个。无法保证每个首现、遮挡、模糊或强透视帧都识别成功。实际角度召回率、背景误检率和相机到显示延迟尚未量化。
- 备份、回归和完整检测离线计时见`log/verification/angle-rescue-075/`。`armor_detector`与`rm_bringup`构建通过，检测包14项CTest全部通过（158个GTest用例，含9项新增补救回归）。117个受保护源码/配置/模型文件哈希一致；原分类方法逐段比对一致。1440×1080控制样本、系统OpenCV4.5.4默认16线程，30次预热和200轮随机顺序配对：两个剪切候选补救的完整detect中位数2.560→2.977ms，P95为3.177→3.625ms；单个断笔样本中位数2.527→3.295ms，P95为3.425→4.408ms。普通三框中位数2.586→2.645ms，P95为3.392→3.402ms。计时仅覆盖Detector::detect，实际相机到屏幕延迟未测。启动方法沿用原命令，退出旧实例并重新启动后加载新代码。

## 2026-11-19：取消前端二次确认等待

- 默认`selection.min_observations=1`、`selection.confirm_time=0.0`，新目标通过现有单帧筛选后当帧输出；多目标容器同步接收新建轨迹的当帧返回结果，最多三个输出。
- 保留0.85分类门限、数字3白名单、面积/宽高比/填充率、去重、一对一关联和歧义拒绝；二维卡尔曼、运动恢复、原始四角、PnP、画框、相机和后端解算保持现有代码及参数。速度初始化仍使用两次真实观测，首次出框不再等待速度初始化。
- 参数校验支持一次观测和零确认时长；显式设置多次观测/正确认时长仍可用于兼容对比。仅默认selection路线取消等待，关闭状态下的旧tracking研究分支参数保留。
- 备份及检查记录位于`log/verification/no-frontend-confirmation/`。修改后退出旧自瞄实例，再按原命令启动；本轮不自动启动相机或控制节点。`armor_detector`和`rm_bringup`编译通过；检测包13项CTest全部通过（149个GTest用例，含9个新增首帧准入回归）。先验证新增用例在旧代码下失败，再验证修改后通过；独立复核及101个受保护源码/配置/模型文件哈希检查通过。尚未量化实景延迟和误检率。

## 2026-11-17：同帧720p预览与亚像素绘制

- 先把1440×1080背景等比缩为960×720、放入1280×720画布并左右各留160像素黑边，再按像素中心映射浮点四角，以`shift=8`定点坐标和`LINE_AA`绘制框线、角点与中心；点号、数字/方向标签和相机中心同样映射到预览坐标，减少先取整绘框再缩图造成的量化跳动。
- 显示任务要求图像与位姿header的时间戳及`frame_id`一致，不一致时仅跳过该预览任务；查看器在解码前按整数ROS纳秒戳拒绝同一源时钟阶段内的迟到/重复正戳，零戳按到达顺序显示且不影响重置计时，传输切换、发布者非空集合不相交、回跳至少1秒或旧戳到达时已连续1秒未接受正戳会重建阶段，阶段边界的旧包与时钟重置仍可能混淆。
- 识别/分类、原始四角测量、二维卡尔曼关联、PnP及后端EKF保持原逻辑和参数；相机仍1440×1080全幅不限速，检测不限速，最新帧预览上限仍75FPS，原启动与预览命令不变。不新增时域平滑、等待队列或旧框保持。
- 构建及检测包13项检查全部通过（138个GTest），查看器18个测试通过；隔离ROS域的虚拟全链路输出装甲板、后端`tracking=true`和1280×720预览，并核对预览头属于对应输入帧。原图与压缩图的查看器解码检查均通过。源码/配置逐文件哈希及节点预览方法外文本比较确认识别、二维卡尔曼、PnP和整个后端解算包保持原样；自瞄已按原参数重启，当前没有相机取流，实景效果未验证。
- 离线预览分配/缩放/绘制基准：单目标中位数1.789→1.533ms、P95为2.359→2.039ms；三目标中位数1.859→1.566ms、P95为2.417→2.093ms。系统OpenCV4.5.4默认16线程，40次预热及500组随机配对；不包含JPEG编码、检测或相机到显示完整链路。0.25原图像素位移时，旧绘制结果逐字节相同，新绘制像素随之变化，证明减少取整损失，不能据此认定实景抖动已消除。见 [预览基准](log/verification/preview-subpixel/benchmark/REPORT.md)。
- 本轮针对绘制量化和迟到帧覆盖，不能消除测量本身的几何噪声，也不保证端到端零延迟。检查记录位于`log/verification/preview-subpixel/`，实景运动效果仍需验证。

## 2026-11-17：排查框抖动，清理重复启动

- 当前运行时发现两套`auto_aim.launch.py`、3个结果图像发布端和3个原图检测订阅端。已停止重复实例并按原参数只启动一套；多套处理同一图像会增加CPU负担，预览也可能交替收到不同处理时刻的结果。此发现不能证明它是历史录屏中全部几何抖动的原因。
- 自瞄入口增加同一用户、同一ROS域的启动互斥，在创建节点前拒绝重复运行。互斥只在启动/退出时执行，不进入取流、检测或预览每帧路径；停止原终端后仍用原命令启动。不同ROS域可分别进行离线测试。构建通过，9个互斥测试和4个查看器回归测试通过；实测重复命令在启动节点前退出。清理后结果图像发布端和原图检测订阅端均为1个。互斥持有至启动进程真正退出，覆盖子节点关闭阶段；强制杀死启动进程但留下孤儿节点的情况仍需人工清理。
- 分析录屏21～25、36～38、48～49秒，框的宽度/角度相对数字有变化，远处小字更明显。单帧轮廓清理和亚像素试验有误差或耗时退化，未直接替换当前四角算法；上轮批量推理不等于几何防抖。当前采到54张原图均没有满足白色阈值的数字，随后USB列表未发现相机，尚无实景几何抖动验收结论。证据见`log/verification/frame-local-jitter/`。

## 2026-11-17：同帧候选批量分类

- LeNet分类改为当前图像内每组最多3个候选、每个候选4个朝向一起推理，最后余项立即处理；不缓存或等待后续相机帧。新增启动只读参数 `classifier_batch_size: 3`，允许1～3，设1可对比逐候选推理。修改后重启检测节点，原启动和预览命令保持不变。
- 减少分类推理调用开销，保留当前轮廓四点、0.85门限、64个粗筛候选上限、最多3轨、历史关联与PnP；未加入时域平滑或预测绿框保持。相机仍1440×1080全幅不限速，最新帧720p预览仍以75FPS为上限。此改动本身不消除几何抖动，也不保证端到端零延迟。
- 本机分类微基准在记录条件下，3候选分类耗时中位数由0.335ms降至0.244ms；这只覆盖候选小图分类，不是完整检测/传输/显示链路。条件与结果见 [微基准报告](log/verification/same-frame-batch/benchmark/REPORT.md)。`armor_detector`、`rm_bringup`构建通过；检测包13项检查全部通过（其中134个GTest用例），包含批量/逐候选结果一致、无效候选行号映射、余项处理、三数字快速位移与空帧清理。生产Detector离线测试的三数字场景中位数为2.699→2.561ms，单数字场景为2.320→2.361ms；结果见 [检测基准报告](log/verification/same-frame-batch/benchmark/DETECTOR_REPORT.md)，不等于相机到显示的完整延迟。新版自瞄已按原参数重启；当前SDK与系统USB列表均未发现海康相机，实时取流/运动效果未验证。

## 2026-11-16：结果预览上限75FPS，检测与采集不限速

- 结果预览固定1280×720，`preview.max_fps`及节点默认值设为75.0；相机仍为1440×1080全幅、`frame_rate=0.0`，检测与Armors先发布且不等待预览线程。
- 预览线程只处理最新待显示帧，75FPS是上限，性能不足时不会补帧；不修改识别、关联、PnP、相机标定及曝光。按原命令启动即可生效。
- 编译通过并已重启为一套新版自瞄；参数读回确认相机1440×1080且采集限速关闭、预览1280×720且max_fps=75.0。当前场景7秒采样：取流平均225.9FPS、检测平均108.7FPS、预览输出平均70.7FPS；数值随场景与负载变化，不是识别率保证。记录保存在 `log/verification/preview-75fps/`。

## 2026-11-16：恢复1080p全幅取流，相机与720p预览均不限速

- 按用户要求恢复MV-CA016-10UC原生1440×1080全幅取流，ROI偏移恢复为(0,0)，恢复完整视野和原始CameraInfo K/P/D；保留像素转换缓冲区与返回值检查。
- 相机 `frame_rate=0.0` 继续关闭设备帧率限制，预览 `max_fps=0.0` 继续不限速；预览仍固定1280×720，完整4:3原图等比缩至960×720并在两侧留边，FPS显示保持。
- 构建与相机包6项CTest通过；实机确认1440×1080原图与CameraInfo同时间戳、原始K/P/D恢复，JPEG预览仍为1280×720。关闭启动时发现的两套旧自瞄后只运行一套新版，预览窗口已打开。最近当前场景采样：取流216.0FPS、检测95.7FPS、预览输出86.4FPS，属于实测窗口而非全场景最大保证；原识别、三框、跟踪与PnP逻辑不变。记录保存在 `log/verification/camera-1080p-unlimited/`。

## 2026-11-16：相机硬件720p取流与内参同步

- 相机在SDK端固定设置1280×720中心ROI，MV-CA016-10UC的偏移为(80,180)；直接减少传输和处理的像素量，裁掉部分全幅视野，不通过软件缩放或拉伸凑成720p。
- 保留1440×1080原始标定文件，发布前按ROI平移K/P主点，焦距和畸变不变；发布Image和CameraInfo均为1280×720，避免尺寸错配和重复裁切。
- `frame_rate=0.0`关闭设备原先60FPS限制，预览仍不限速；设备报告的ResultingFrameRate仅为能力值，不视为实测帧率。硬件试读确认ROI和限速开关均可设置，并取得5帧真实1280×720 Bayer图像。
- 像素转换前分配正确目标缓冲区、检查转换返回值，异常尺寸不发布；修复旧首帧仅reserve导致目标长度为0的问题。初始化失败会释放设备句柄。
- 构建与相机包6项CTest通过（含3项标定几何回归）；实机读回硬件ROI为1280×720、偏移80/180、相机限速关闭，并配对验证原图和CameraInfo的时间戳、K/P/D以及JPEG尺寸。当前无已识别目标场景的8秒采样：取流约383～387FPS、检测约223～256FPS、压缩预览接收约201FPS；不是带目标识别率、GUI刷新率或运动场景验收。已启动一套新版自瞄与720p FPS预览，运行入口保持原命令；记录见 `log/verification/camera-720p/`。

## 2026-11-16：预览实时FPS与取消输出限速

- `scripts/view_image.py`在720p画面右上角显示实时FPS，按单调时钟统计最近1秒内成功解码并提交显示的新画面，每0.25秒更新数值。重复刷新旧帧不增加计数，断流后降至0；原图/压缩预览使用同一逻辑。
- 识别结果与查看器保持1280×720，节点拒绝其他预览尺寸。`preview.max_fps`默认改为0，异步最新帧线程不再受30Hz人为限速；空闲时仍等待新任务，最多保留1个处理中和1个待处理任务。正数仍可显式选择1～120Hz限速。
- 检测、分类、关联和PnP保持回退后的版本；相机参数、原图及CameraInfo保持原设置。启动命令不变，重启检测节点与预览窗口生效。实际帧率仍受相机、检测和传输速度限制。
- 构建通过；检测包13项CTest全部通过（含130项C++用例），4项FPS/叠字检查、8项原图/压缩预览回归及隔离ROS域无相机联调通过。联调读回 `preview.max_fps=0.0`，实际JPEG解码为1280×720，并验证debug关闭/恢复和同帧输出。未重启用户自瞄或相机，真实显示帧率由用户实机观察；记录见 `log/verification/preview-fps/`。

## 2026-11-15：识别结果优先发布与异步最新帧预览

- 检测及PnP完成后先发布Armors和轻量诊断，再提交不可变的同帧预览快照。绘框、二值图/数字拼图、缩放及图像发布中的压缩编码移到独立预览线程，最多1个正在处理与1个待处理任务；待处理旧帧被新帧替换，避免显示队列积压。关闭debug或卸载节点时先停止并等待线程，再销毁发布者。
- 新增相机取帧调用/像素转换/发布、检测TF/检测分类关联/PnP/Armors发布及帧龄、预览排队/绘制/发布及帧龄的低频计时，约每2秒汇总均值、P95、最大值和样本数；P95使用最近最多256个样本。预览另记录累计替换帧数。相机与检测器使用启动只读参数`timing.enabled=true`、`timing.interval=2.0`控制计时；图中延迟标记改为Armors发布后采样的`Result age`，避免沿用PnP之前的旧Latency含义。
- `diagnose_detection.py --counters-only`增加低频计时订阅，保存每个来源最近窗口，兼容缺失的新消息类型并提示未采集到的阶段；仍无图像/TF采集。当前图像header在像素转换后赋值，SDK等待又包含等下一帧，因此结果/预览帧龄不能解释为曝光到屏幕的端到端延迟。
- 三框独立关联、确认/恢复门限、曝光与增益、模型推理、相机标定、固定角点及后端EKF保持现有设置。原启动与预览命令不变，修改后重启整套自瞄。rm_interfaces、rm_utils、armor_detector、hik_camera编译通过；检测器整包CTest通过（129项C++功能用例，含6项线程/替换及4项计时统计检查，另含格式和静态检查），相机包5项检查通过；5项计时解析和原9项诊断检查通过。无相机、虚拟串口的隔离ROS验证97帧同时间戳720p JPEG预览、前后端结果、两类低频计时、debug关闭再开启及干净退出。未启动真实相机、未改曝光/识别门限，也未量化真实快速转动的延迟改善，真实快速转动延迟仍需实机比较。修改前备份路径记录在`log/verification/async-preview/backup.json`。

## 2026-11-15：最多同时三个识别框

- 新增最多3条轨迹的选择容器，逐轨复用当前单目标选择器的卡尔曼预测、连续确认及短时恢复；候选一对一分配，不重复输出同一候选，歧义时保守拒绝。每条轨迹仍需至少2次连续观测及0.04秒确认，保留0.10秒预测、0.20秒受限恢复与0.25秒身份超时。
- 默认 `selection.max_targets=3`，允许1～3；输出0～3个本帧真实框及对应四角给PnP，缺测时不制造测量。下游三维解算器继续选择一个目标瞄准。当前检测类别与物理模型仍只配置数字3，不自动开放其他数字。
- 数字小图旋正、1.88比例上限、原相机标定/手测尺寸、720p预览和旧tracking/ECC关闭状态保留。全图检测和分类调用次数不变，多框PnP可能增加计算量；本轮不修改曝光或实施延迟优化。启动命令不变，修改后重启整套自瞄。
- 三轨诊断沿用原消息，SELECTED和预测/保留/续接布尔值按任一轨汇总，有效候选不重复计数。检测包编译通过，整包CTest通过（119项C++功能用例，含10项新三框用例及原38项每轨用例，另含格式/静态检查）。无相机、虚拟串口的隔离ROS链路读回max_targets=3及原预测/恢复参数，并验证21帧前后端诊断配对。现有实机进程未重启，用户停止旧实例后按原命令启动新版；真实三板效果仍待实机比较。修改前备份路径记录在 `log/verification/three-targets/backup.json`。

## 2026-11-15：前后端丢失诊断、EKF修复与短时续接

- 细分二维选择的首次确认、无候选、无效候选、关联拒绝、歧义与上下文重置状态，记录预测参与、身份保留和实测续接；新增后端 `/armor_solver/debug_tracking`，区分输入过滤、三维位置/角度关联拒绝、有效测量、纯预测、恢复及时间异常。诊断脚本沿用原命令和计数模式，按图像时间戳有界配对前后端，避免把不同帧误判为同一次丢失；候选与阶段计数仍不是真实目标召回率。
- 补齐已锁定目标实际漏帧后的受限恢复：`selection.recovery_timeout=0.20`秒，超过正常0.10秒外推时限后，匹配中心停在最多0.10秒的预测位置，只接受唯一且通过原数字/尺度/语义角点检查的候选；预测偏移仍最多2个框对角线，0.25秒身份过期。恢复立即输出本帧实测四角，无测量时不补画绿框或制造PnP输入。
- 修复后端EKF连续漏测协方差传播、重新捕获协方差重置及Q中z/yaw轴系数引用；补充时间戳校验、长停顿重置和按最后有效测量实际时间判丢失。短时丢失后匹配成功直接恢复跟踪，避免重复初次确认或带着过期速度重新捕获。保留原有运动模型，不把任意手持急加速等同于车体匀速/自旋。
- 原数字小图旋正、1.88比例上限、手测尺寸、相机内参、固定角点顺序和720p预览保持；现有启动命令不变，修改后需要停止旧实例并重启整套自瞄。rm_interfaces、rm_utils、armor_detector和armor_solver编译通过；检测器及解算器整包CTest全部通过（121项C++功能用例，另含格式/静态检查），9项诊断汇总检查通过。无相机、虚拟串口的ROS链路验证新参数、10帧前后端诊断配对，实际计数脚本获得6帧配对且无消息缺失提示；计数模式没有图像或TF采集。检查进程已退出，未启动真实相机，真实快速移动效果仍待实机比较。修改前备份路径记录在 `log/verification/tracking-recovery/backup.json`。

## 2026-11-14：二维单目标运动预测关联

- 在回退版本的轻量单目标选择器中加入图像中心横纵位置/速度四状态卡尔曼，用相机时间戳预测候选匹配位置；保留首次至少连续2次且0.04秒确认、数字/尺度/语义角点检查及歧义拒绝。预测合理的候选优先，原位置门限作为急停或反向的保守兜底。
- 预测外推最多0.10秒，中心偏移最多为上次框对角线的2倍，并对不确定性扩门设上限。漏检保留短时身份但不刷新最后观测时间，0.25秒未接回后重新严格确认；时间或图像上下文异常时清空运动状态。
- 新增selection启动参数：`motion_enabled=true`、`prediction_horizon=0.10`、`max_prediction_scale=2.0`、`measurement_noise_px=2.0`、`acceleration_noise=3000.0`。旧 `tracking.enabled=false` 分支保持关闭，selection内的运动预测独立开启；修改参数后需重启检测器。
- 全图检测、分类器推理次数、小图旋正、1.88比例上限、固定角点顺序、原始标定/手测尺寸和720p预览保持原有路线。输出只含本帧实测四点；没有测量时不画旧框或预测框，不把预测四点送入PnP。本轮未修改三维EKF或恢复预览平滑。
- 检测包编译通过；33项二维选择/运动关联、15项检测/分类及3项几何检查全部通过，覆盖旧位置门限外续接、短漏帧、急停反向、背景/歧义拒绝、预测上限及状态清零。隔离ROS域的无相机/虚拟串口启动检查读回全部新参数，并确认旧tracking分支关闭、小图旋正/1.88/720p保持。真实快速移动效果仍待实机比较；未重启用户正在运行的自瞄。修改前备份路径记录在 `log/verification/selector-kalman/backup.json`。

## 2026-11-14：按用户选择回退至防抖修改之前

- 恢复 `before-preview-stability-20261114_105356.tar.gz` 中的检测节点、头文件、CMake、参数及说明，以及 `before-selector-motion-20261114_105436.tar.gz` 中的单目标选择器和测试；删除本轮新增但未交付的预览平滑模块。
- 保留数字识别、小图旋正、四方向批量推理、0.85分类阈值、宽高比0.20～1.88、同帧诊断、720p预览和原有相机标定/手测尺寸。撤销本轮预览防抖与新增关联速度预测，不代表距离盲区已修复。
- 回退前已完整备份当前检测包、参数和三份根文档。源码恢复后与指定备份逐文件校验一致；构建通过，15项检测/分类及16项单目标选择检查通过。另发现两套自瞄同时运行，已停止旧实例、重置ROS发现缓存，并重启一套回退版自瞄与压缩预览。
- 备份路径、恢复文件哈希、构建/检查日志与当前运行PID保存在 `log/verification/rollback-before-preview/`。

## 2026-11-14：实机阶段采样与失败原图配对

- 发现运行中的自瞄实例仍使用上限1.10和旧调试消息，已停止旧实例并启动一套新版实物相机+虚拟串口自瞄，读回上限1.88，新同帧统计可用。当前实例PID及日志记录在 `log/verification/pitch-live/runtime.json`，避免再启动重复实例。
- 第一段5秒样本收到201帧调试统计，轮廓过滤通过143帧、二维选择输出140帧、PnP输出103帧；37帧已有二维输出但无位姿。该段计数包括进出视野与背景，不能当作真实目标召回率。保留的首帧/亮帧/末帧数字ROI均以高于99.98%的分数分类为3，不能据这些成功图认定剩余分类失败原因。
- 新增诊断选项 `--failure-samples N`（0～12，默认0），按原图时间戳与光学frame匹配调试消息，保存有界失败图及候选统计，每阶段最多2张；先观察有效目标，再允许1秒内位置/面积接近的失败候选，排除采样前后的空场景。仅手动诊断启用，不改变检测节点、模型或推理次数。
- 第二段5秒配对采样的候选失败图主要为灯具/背景，未获得完整数字仍可见的可靠分类失败图，因此本轮未默认加入逐行拉伸、凸包逆透视或替换模型。剩余透视分类与真实四角问题仍待有效失败图定位。
- 修正诊断的阶段名称为 `candidate_filters`，因为分类通过后也可能被类别白名单拒绝，不能一概称作几何失败。Python编译及定向配对检查通过，覆盖先见目标、时间戳双向配对、过期、阶段/总数上限、空场景和有界缓存；未运行全工作区回归。证据在 `log/verification/perspective-next/`。

## 2026-11-14：俯仰比例过滤与分阶段拒绝统计

- 将 `digit.max_number_aspect_ratio` 的源码默认值和活动YAML从1.10改为1.88，下限0.20保留。依据手测数字比例6.25/10.2作弱透视方向对称近似，减少俯仰压扁后的误过滤；不表示已验证某个实机角度，也不解决梯形透视、断笔或分类分数不足。
- 扩展现有 `DebugArmor/DebugArmors`：记录原图时间戳、粗筛拒绝计数、分类/轮廓过滤/二维确认后的数量、PnP输出及可用性；每个候选记录首个拒绝原因、宽高比和前景占比。调试消息在同帧PnP结束后发布，只有存在调试订阅者时才发送，不新增逐帧日志。
- 轮廓过滤改为每候选一次评估，复用连通域现有前景像素计数，去掉默认路径重复的countNonZero和最终重复筛选；保留小图旋正、四方向一次batch及0.85分类阈值。本轮不增加角度枚举或模型推理次数。
- `diagnose_detection.py --seconds 12 --counters-only` 只订阅调试/位姿消息并读取检测参数，不订阅、解码或保存图像，不监听TF。报告新增各阶段总数、候选拒绝原因和每帧停止阶段；原完整快照命令仍可用。根README/read同步更新。
- 检查：rm_interfaces与armor_detector构建通过；15项检测/分类和3项几何用例通过，包括旧上限拒绝/新上限通过、超界仍拒绝、分类与比例拒绝区分、粗筛原因及空帧清零；代码格式、Python编译通过。隔离ROS域的2秒合成消息检查验证新消息、原因/阶段汇总、数组参数转换，以及仅计数模式没有图像/TF采集。
- 未启动真实相机、未测真实俯仰召回或新的端到端延迟、未运行全工作区回归。结构化统计为后续实机定位提供依据，不能把候选拒绝数当作目标漏检率。证据与修改前备份路径在 `log/verification/pitch-gate/`。

## 2026-11-14：分类前小图旋正与批量推理

- 默认开启只读启动参数 `classifier_deskew=true`。沿当前轮廓旋转矩形直接仿射采样20×28数字小图、左右各补4像素，四个朝向合为一次batch推理，替代四次串行网络调用；没有增加角度枚举、整图旋转或等待帧。
- 获胜小图对应的原图四点按同一方向循环移位，分类后不再按屏幕方向重排。相机图像、K/D、物理尺寸、0.85分类阈值、单目标确认及EKF保持原配置。本轮只处理平面内倾斜；透视四角、快速运动关联和已发现的EKF问题留待后续逐项处理。
- `classifier_deskew=false` 后重启可恢复水平裁切输入，四方向批量推理仍保留。根README/read同步更新，启动命令保持原样。
- 定向检查：构建通过，12项检测/分类与3项几何用例通过，覆盖±5°、±15°、45°附近、整90°加小角度、非零ROI、原图角点语义、batch与串行同输入得分及无效输入清理。未运行全工作区回归或启动实机。
- 同机Release C++、系统OpenCV4.5.4、16线程、预热后A/B/B/A离线对比：单候选分类中位数0.234～0.242ms降至0.104～0.107ms，P95为0.312～0.322ms降至0.135～0.165ms；24候选1440×1080整帧检测中位数8.089～8.106ms降至5.246～5.276ms。同一参考图17个旋转角通过数13/17→17/17（新增±30°、±40°）；两张原生相机裁切图的10组小角度输入均保持通过。
- 单目标整帧耗时尾部仍有调度波动：新版−12°场景一轮P95为3.487ms，旧版对应2.920～2.966ms，不能保证每帧或所有尾延迟下降；上述耗时不含相机、DDS、显示、PnP和解算器，不代表真实倾斜视频或比赛验收。证据、复现基准和修改前备份路径保存在 `log/verification/classifier-deskew/`。

## 2026-11-13：背景过滤与最终单目标输出

- 默认 `digit.allowed_numbers=["3"]`、`classifier_threshold=0.85`。保留最多64个候选供筛选，类别白名单作用于检测/画框，而不仅是PnP。
- 增加旋转包围框前景占比0.15～0.90及数字自身宽高比0.20～1.10过滤，配合原有面积、边长和触边拒绝，过滤实心白块、过疏碎片和明显不合理比例。
- 新增轻量 `selection.enabled=true`：首次至少2次连续观测且满0.04秒；确认后优先关联原位置、尺度和语义角点，短时缺失/歧义时输出空，0.25秒后重新确认。最终只画/发布0或1个当前目标，不用预测坐标或最大背景块强行填框。
- 模板/ECC与旧多目标二维关联保持关闭；固定四点顺序、手测几何、相机标定和720p压缩预览保留。选择参数在selection段修改后重启；类别名单、分类阈值和轮廓门限可在线调整，调整会清空短时选择状态。
- 已完成构建和148项包内检查（0错误、0失败、0跳过），已经结束的虚拟自瞄链路返回通过。用户要求加快后停止剩余ROS专项回归和实机检查，不声明现场误识别率已验证。日志在 `log/verification/background-filter/`，修改前备份路径记录在该目录summary.json。

## 2026-11-13：恢复上一版数字轮廓四点路线

- 默认 `registration.enabled=false`、`tracking.enabled=false`：恢复每帧数字前景分割、连通域裁切、LeNet数字/方向分类、轮廓旋转外接矩形四点，再进入PnP。关闭模板时不加载模板图片、不运行ECC；关闭新增二维关联时不等待连续确认，不进行预测ROI搜索或显示该分支的预测框。
- P0左下/P1左上/P2右上/P3右下的语义顺序、原始像素坐标、用户手测几何、相机K/D、3px位姿门限、720p压缩预览及下游原有三维跟踪保留。轮廓四角仍是虚拟包围角，未实现新的裁切后端点细化，也不代表已修复背景误识别或距离漏检。
- 模板及二维关联模块保留为关闭的研究分支。默认轮廓路线仅将本帧分类通过的四点送入位姿候选；预测数据仍不能作为新鲜PnP输入。
- 本轮构建通过，检测包123项检查0错误、0失败、0跳过（63项C++功能用例）；虚拟自瞄链路通过。ROS检查验证关闭配准时指定不存在的模板路径仍可启动，关闭二维关联后模式切换第一帧即可输出本帧检测，以及空帧不发布旧位姿、标定/尺寸门限和720p输出。大图回归继续使用专用loopback共享内存配置，未改变真实运行环境。
- 根README/read已改为当前默认路线，历史模板和720p结果留在下方日期记录。检查证据位于 `log/verification/envelope-restore/`；修改前备份：`.local-deps/readme-backups/before-envelope-restore-20261113_214511.tar.gz`。

## 2026-11-13：720p预览与距离漏检排查

- 识别结果调试图默认输出1280×720、最高30Hz，保留完整视野：1440×1080等比缩为960×720，左右各留160像素黑边。绘制与发布限频，检测、Armors和PnP仍按原始图像处理；相机K/D、物理尺寸和固定四角顺序不变。
- 查看器保持原命令，默认发现并优先使用 `/compressed`，只有原图时自动回退；支持 `--transport raw/compressed` 和直接压缩话题。接收线程保留最新帧，主线程解码、等比缩放和刷新720p窗口，连续坏图不会绕过首次有效图像超时。
- 录屏可见反复漏检区间，并且漏检时显示的处理延迟更高。清晰模板和两份原生相机图的受控尺度扫描未复现相同盲区；拍屏图的轮廓门限出现非单调通过，但手机拍屏的莫尔纹/透视不能代表原生漏检输入。用户选择先完成720p，距离漏检尚待真实原始漏检帧进一步定位，本轮未调整识别门限或声明已修复该问题。
- 修改前备份：`.local-deps/readme-backups/before-720p-scale-fix-20261113.tar.gz`。本轮软件检查记录归档到 `log/verification/720p-preview/`；实际显示帧率与现场识别效果由用户验证。
- 软件构建通过；检测包123项检查0错误、0失败、0跳过，其中63项C++功能用例包含720p视野/比例/源图保持和60→30Hz节流。查看器8项独立ROS检查通过，覆盖压缩优先、原图回退、强制选择、延迟发布者和无效解码超时；这些是软件检查，不是GUI实际帧率测量。
- 虚拟数字检测→PnP→下游跟踪通过；ROS回归确认输入1440×1080、输出1280×720，并通过标定尺寸、空帧新鲜度及模式切换检查。该脚本的默认传输单帧检查遇到丢包超时，最终用本次检查专用的32MiB共享内存配置完成，未修改系统或实际运行的DDS设置；默认传输失败日志和最终通过日志一并归档。

## 2026-11-13：数字模板四点与连续帧关联

针对数字包围矩形不能保留一般透视形变、单帧角点身份跳变的问题，改为完整字形配准加独立二维目标关联，启动入口和逐终端命令保持原样。

- `minAreaRect` 仅提供初值；在去畸变坐标中拟合模板，用前景重叠、精度/召回率、双向轮廓距离、分区支持及四边形有效性共同检查，失败不回退为可输出位姿的外接框。
- 参考四角固定为目标自身的P0左下、P1左上、P2右上、P3右下，通过同一个单应变换投影并还原到原图；目标转动时不按屏幕位置重新编号。
- 当前 `digit_3.png` 为220×357的照片裁剪，明确不是已验证的正视度量模板。配置显式保存 `[0,356, 0,0, 219,0, 219,356]` 四个参考像素点，换图/裁剪/加边时需一并更新。仅数字3配置了模板及本次实测模型，其他类别保留候选诊断。
- 在PnP之前按真实图像时间戳为每个目标维护独立二维ID；新目标连续确认，关联检查位置、尺度和语义四角，拒绝歧义和异常。有效观测保留当前测量坐标；短时预测单独标记，仅用于搜索和显示，`pose_points_valid=false`，不进入当前Armors/PnP。
- 默认至少2次观测及0.04秒确认，预测外推最多0.10秒，未观测0.25秒过期；追踪期搜索预测区域，每0.25秒全图搜索。时间倒退、分辨率/光学frame、模式或检测参数变化时清空二维状态。
- 增加投影前景可见性及字形四侧极值区域轮廓检查，拒绝裁切字形通过形变配准产生错误角点；区分候选、已确认观测和预测，预览只对当前已确认测量画绿色四点，短时预测以黄色虚线标记。
- 修复相邻同号目标后出现时无法建立新ID、间断候选累计确认、歧义相遇后复用不确定ID，以及动态修改颜色后再次选择原模式未重置关联的问题。
- 板135×125 mm、数字62.5×102 mm及左/右35.5/36.1 mm、上/下13.3/8 mm全部保留原值；K/D与3px重投影门限不变，继续默认关闭未知安装俯仰的BA先验。
- 同步更新根README的数据流/核心文件和read的识别结果、参数及排错说明，保留原有终端顺序、相机和串口入口。

**软件验证：** 检测包构建通过；包内114项检查0错误、0失败、0跳过，包含59项C++功能用例、格式与静态检查。已通过虚拟自瞄的数字检测→PnP→下游跟踪联调，以及原图尺寸不匹配拒绝、无效标定恢复、参数校验、空帧不发布旧位姿、恢复观测和模式/颜色切换重新确认的ROS回归。模式切换回归测得旧模式已确认为1个目标、新模式第一帧为0个，随后重新确认。最佳努力传输的单帧丢包会重试完整状态场景，不能用其他时间戳代替被检查帧。

XML校验首次遇到ROS网站HTTP规则文件不可用，改用官方 `ros-infrastructure/rep` 的XSD本地缓存完成同一校验，未禁用检查。日志、汇总和可移植XML catalog保存在 `log/verification/digit-stability/`。实机效果按用户要求自行验证，本轮未量化识别率、显示帧率、测距或姿态稳定性改善；照片模板的物理精度仍需正视参考和已知距离/角度的实测确认。

修改前源码备份：`.local-deps/readme-backups/before-digit-template-stability-20261113_194035.tar.gz`。

## 2026-11-12：无灯条数字四角自瞄试验

用户要求采用手测尺寸原值，删除灯条识别，并更新根目录三份说明。

- 删除Light、灯条配对/PCA角点修正、DebugLight/DebugLights及相关参数和发布订阅；改为数字前景分割、连通域候选、四方向LeNet分类、旋转外接矩形四角。
- 保留原图坐标和CameraInfo，四角按数字自身方向排序。没有旋转原图或把手机照片套用海康内参。
- 原样录入板135×125 mm、数字62.5×102 mm、左/右35.5/36.1 mm、上/下13.3/8 mm。左上留白定位；右下仅记录，不平差。板中心坐标原点、PnP/BA和投影共用同一模型。
- 当前仅数字3输出本次模型的位姿，其他类别仍可显示二维结果；默认关闭未知安装俯仰的BA先验。
- 诊断脚本改为统计数字候选/分类/位姿；测试替换旧灯条图片断言，并保留畸变、方向、历史与异常输入回归。
- 实机调曝光暴露旧相机回调将double按int读取而导致节点退出，已统一为浮点读取和浮点范围描述，启动时检查SDK读写返回值。SDK实测Gain范围0～17.0166，旧gain28不合法；统一相机两份配置为曝光10000.0微秒、gain8.0。
- 最终软件验收：37包全量编译完成；相机修复后再次运行 `check_workspace.bash`，435项检查，0错误/失败/跳过；36个启动描述、126个动态库通过；虚拟自瞄回放已识别3并进入tracking，PTY协议、TEB、导航地图、行为树和无界面Gazebo通过。
- 29项C++功能用例覆盖3项手测几何、6项数字检测、20项位姿回归；ROS检查覆盖分辨率不匹配后恢复、无效标定恢复、debug切换、参数负值/整数溢出拒绝、几何只读。独立代码审查发现的整数窄化问题已由失败回归复现并修复。
- 实机已连接，使用MV-CA016-10UC原图和结果均1440×1080，标定URL和TF正确；曝光double在线设置、错误整数类型和负范围拒绝、持续取流验证通过。当前启动真实相机+虚拟云台，不连接真实串口。
- 实时效果**尚未通过测距/姿态稳定性验收**：居中对焦后20秒样本560个Debug帧均出现已分类3，556个Armors帧仅10帧有位姿；部分小候选的估计距离异常，未验证真实距离。对应静态大字四角IPPE最佳RMS为3.45068px，超过3px门限；独立对照先去畸变再取框仍为3.34489px，六自由度细化仍超过3px。保留测量原值和3px门限，没有为让结果通过而放宽。
- 结论：无灯条数字/四角提取已接入并能运行；包围矩形不能保留一般透视形变，当前近似不能视为稳定自瞄定位。后续要提高位姿精度，应验证模板映射或真实固定特征对应，不把二维框稳定当成PnP稳定。证据在 `log/verification/digit-migration/` 与 `log/live_digit_trial/`。

## 2026-11-11：相机预览负载优化

根据录屏与当前进程排查：相机 CameraInfo 稳定约 60 Hz，原图大消息接收/预览存在间歇；旧预览 OpenCV 默认使用 16 个线程，接收和界面共用一个循环，且重复绘制没有更新的帧。

`scripts/view_image.py` 改为独立 ROS 接收线程、只保留最新待显示帧、无新帧不重复绘制，并将预览端 OpenCV 限制为 1 个线程。命令行用法保持不变，图像话题和相机配置不变。

保存的 1440×1080 RGB 图像以 60 Hz 回放，在本机 DDS 与 Xvfb 窗口对照中，处理约 32.8 → 53.5 帧/秒，CPU 约 109.2% → 64.7%；重复绘制从 320 次/收到 194 帧，改为 316 次/处理 316 帧。无图像超时、无效图像超时、恢复解码及退出清理检查通过。

完整工作区软件检查再次通过：429 项检查 0 错误/失败/跳过，虚拟自瞄、PTY、导航资源及无界面仿真通过。

这是保存图像的对照结果；录屏后设备枚举为 0，尚未完成修改后的真实相机帧率复测。记录在 `log/verification/preview-performance/`。相机重新接入后，重开原预览命令即可使用新程序。

## 2026-11-11：运行手册按实际操作顺序重写

按用户反馈重新组织根目录 read.md：先写启动前准备，再写相机、自瞄、导航。各功能统一说明设备条件、终端数量、A/B/C/D 的逐步命令、成功表现和停止顺序。

- 相机固定为 2 个终端；相机加虚拟云台自瞄为 3 个终端；无硬件自瞄为 2 个终端。
- 实车导航明确模型、导航、底盘、检查 4 个终端，只看定位时省略底盘；补上当前导航入口未启用的模型/雷达安装 TF 前置步骤。
- 运行步骤使用当前路径和实际参数；编译/诊断放到末尾，需要时再查。参数推导、长接口表和历史结果不再穿插于启动流程。
- 保留真实/虚拟云台区别、颜色切换、当前串口控制开关、建图与已有地图导航的选择，避免重复启动相机/串口/雷达。

重写前的 read.md 与日志备份：`.local-deps/readme-backups/before-workflow-rewrite-20261111.tar.gz`。本次运行手册核对命令、文件路径和文档链接，不启动真实云台或底盘。

## 2026-11-11：文档集中整理

按用户要求，将主要说明集中到**仓库根目录**：

| 文件 | 职责 |
| --- | --- |
| `README.md` | 代码总体脉络、模块连接、核心文件、接口、包索引及第三方来源 |
| `read.md` | 功能与详细运行：环境、编译、节点、相机、自瞄、串口、导航/仿真、排错 |
| `CHANGELOG.md` | 本地修改、验证记录和历史边界 |

### 合并与删除

整理前有 33 份 README，以及 9 份其他项目说明；保留重写后的根 README/read，合并删除 40 份旧文件，新增本日志。项目主入口从分散的 42 份说明收敛为 3 份。第三方 CHANGELOG、CONTRIBUTING、LICENSE 和 SDK 授权文件另行保留。

| 原说明 | 有效内容的去向 |
| --- | --- |
| `README_AUTO_AIM.md` | 自瞄、颜色模式、图像、TF、参数和排错合并到 `read.md` |
| `README_ROBORTS_SETUP.md` | 真实/虚拟驱动区别、端口、协议、控制开关、反馈和 PTY 合并到 `read.md` |
| 旧 `read.md` | 结构拆入 README；运行部分按当前本机重写；历史迁入本日志 |
| `large_armor_removal_report.md` | 小板和 1 号能力写入 README/read；实施结果与验证边界迁入 2026-11-07 条目，删除实施前的冗长计划和失效行号 |
| `report_ros_integration.md` | 当前节点/接口/配置并入 README/read；保留未完全接入功能与待复核问题，删除已失效的“缺包/未编译”结论 |
| `tracker_ballistics_report.md` | 跟踪/EKF/解算原理并入 README；静态分析遗留事项归入本日志的待复核表 |
| `JF_vision/文件说明.md` | 核心代码阅读顺序与消息语义并入 README，详细操作归入 read |
| 各子目录 README | 模块职责、独有参数/工具、上游来源和许可说明集中保留；删除重复安装/测试模板 |
| `RoboRTS-Base/docs/node_api.md`、`docker.md` | 接口以当前 ROS 2 实现和 read 为准；删除旧 ROS1/Noetic 操作教程 |
| 两个 LIO 的 `Log/guide.md` | 输出目录含义并入 read，删除空泛的目录占位说明 |

纠正文档中的 `/home/wxa` 等旧机器路径、旧 g2o/Sophus 前缀、旧日志位置、12 包/37 包统计混淆、已经移除的 FYT 真实协议和旧导航入口。明确当前串口为 `/dev/ttyACM0`、控制发送开启，以及真实 RoboRTS 当前不自动同步检测颜色；本次没有修改这些实机参数或算法。

MultitargetTracker 原目录 README 的上游来源与 GPLv3 声明移入根 README；源文件对 README 的注释同步指向仓库根入口。保留其他许可、版权声明及第三方历史。

整理前的完整项目说明快照：`.local-deps/readme-backups/before-consolidation-20261111_193842.tar.gz`。更早的 README 原稿仍在 `.local-deps/readme-backups/20261111`。备份不参与构建和主文档索引。

### 本次整理验证

<!-- CONSOLIDATION_CHECKS -->
- 三份主文档均位于仓库根目录；40 份旧说明已删除并可从完整备份恢复。
- 74 处本地链接/锚点、47 段 Shell 示例语法通过；14 个 launch 示例完成 `--show-args` 检查，8 个可执行入口确认存在。
- 按 read 中的原样命令，在隔离本机 DDS 域分别开启模型、虚拟串口、检测和解算四个节点，节点发现与完整相机 TF 通过；仅反馈参数副本生成正确。
- 清理两个指向已删 README 的安装链接；重新构建 37 包通过，编译数据库仍为 601 条。
- 完整 `check_workspace.bash` 再次通过：429 项检查 0 错误/失败/跳过，36 个启动描述与 126 个动态库通过，虚拟自瞄、测试图、PTY、TEB、地图/行为树及无界面 Gazebo 均通过。
- 27 份许可、第三方 CHANGELOG/CONTRIBUTING 文件与整理前哈希一致。源码仅调整 9 处文档注释引用；算法、实机配置和控制开关保持原值。
- 本轮未打开真实相机、雷达或串口；真实设备命令仅核对参数/可执行入口，未将其写成实机通过。

日志：`log/verification/document-consolidation/`，包括 build.log、acceptance.log、document-checks.json 和各节点检查输出。
<!-- END_CONSOLIDATION_CHECKS -->

## 2026-11-11：本机全工作区环境与路径修复

### 依赖与构建

- 补齐 Nav2、Gazebo、BehaviorTree.CPP、PCL、protobuf 等系统依赖，提供系统安装、固定源码依赖安装和全量构建脚本。
- g2o、Sophus、Livox-SDK2 统一使用项目固定版本；xmacro、sdformat_tools、rmoss_gz_resources 和 Python 依赖由 `.local-deps` 管理。项目资源补丁保存在 `scripts/patches`。
- 系统 Python/CMake/OpenCV 优先，避免 `/usr/local` OpenCV 4.10 与 Humble cv_bridge 混用；CMake 导入目标统一头文件与库的版本。
- 构建/安装移到英文缓存，环境加载英文物理前缀，修复中文路径对消息生成、Gazebo XML/模型 URI 的影响。保留迁移前产物，生成实际编译数据库并更新父目录/源码目录的 VS Code 配置。
- 修复头文件/生成消息/包依赖、安装资源、地图 YAML、PCD、行为树和旧 launch 包名；LIO 输出改为可写目录，脚本通过自身位置定位仓库。

### 运行适配与代码修复

- 六个 TEB Python 工具适配 rclpy 和 ROS 2 消息，修复时间/浮点字段、MAT/SVG 导出与绘图问题。
- Livox IMU 队列入队补全 slot，增加 slot、handle、时间与测量字段的回归测试。
- 修正运动观测仿函数的输入维度标注，保持原有接口与数学行为。
- 仿真本机编译障碍物插件，修复插件/扫描路径、xacro 引号、GUI 参数和 world 保存时间导致的生成超时；CSV 工具接受显式路径。
- 补齐真实 cppcheck 执行；RapidJSON 按第三方规则处理，Livox 采用 ROS uncrustify，不同时套用冲突的 Google cpplint 格式规则。未删除功能测试。

### 当轮验收

| 检查 | 当轮结果 |
| --- | --- |
| 全量构建 | 35 项目包 + 2 个资源/描述依赖，共 37 包通过 |
| 编译数据库 | 601 条记录 |
| 完整 CTest/lint | 429 项，0 错误、0 失败、0 跳过 |
| 环境/路径回归 | 11 项通过 |
| 系统依赖 | rosdep 全部满足 |
| 启动入口 / 动态库 | 36 个启动描述、126 个 ELF 库通过，无缺失依赖 |
| 虚拟自瞄 | 检测、解算、虚拟姿态、模型及完整相机 TF 通过 |
| 固定图像 | 6 个装甲、6 条方向文本；debug 切换、无效内参恢复通过 |
| PTY 模拟串口 | CRC、分片反馈、角度/TF、控制开关、命令尺度与非法浮点拒绝通过 |
| TEB / 导航 / 仿真 | 六个工具、地图激活与接收、默认行为树插件、无界面 Gazebo 生成机器人与时钟通过 |

日志保存在 `log/verification/acceptance-final.log` 等验证目录。以上结果没有连接真实相机、雷达或串口，没有向真实下位机发送控制。真实数据精度、硬件控制、场地导航效果和旧 Docker 流程不在当轮通过范围内。

## 2026-11-07：只保留小板并放行 1 号

本条合并自原大装甲板删除报告，记录此前已实施的代码变化：

- 检测器仅接受小板几何范围，删除大板参数、类型常量、数字裁剪、PnP/BA 尺寸分支与显示分支；保留小板 133×50 mm 模板、模型和标签。
- 分类过滤取消编号 `1` 的额外排除，仍保留置信度、忽略类别、base 与无效类型过滤。
- 解算入口拒绝非 `small`；过滤后空帧继续推进跟踪丢失状态。普通目标四面、前哨三面；消息结构和串口协议保持兼容。
- 配对搜索保守覆盖不等长灯条，保留既有姿态/畸变/历史辅助回归。

原报告记录 `test_detector` 6 项、`test_pose_estimator` 18 项、`test_small_armor_input` 3 项，共 27 项功能用例通过。此数字是当时选定功能范围，不能与后来的全仓库测试总数等同。

1 号过滤、合成几何和消息注入用例不替代真实 1 号图像识别率；固定六类样图不含 1 号。点阵装甲适配、斜视大板误判率、真实 1 号回放与实机性能没有由本次删除支持自动完成。报告引用的赛规手册及旧机器 PDF 路径不再作为本机运行入口。

## 2026-10-31：PnP 方向诊断与结构说明

本条合并自旧 read.md 的历史记录：

- IPPE 多候选采用相同约束与重投影标准，BA 优化 yaw/平移；普通板和前哨的安装 pitch 可配置，包含畸变模型。
- 增加候选数量、有限值、正深度、重复解、角度不确定度和弱历史关联处理；输出 LEFT/RIGHT/FRONT/UNKNOWN 诊断。
- 方向是相对视线的法线偏角；显示符号不改变四元数，UNKNOWN 仍可发布最优姿态，未改变 ROS 消息或下游控制协议。
- PnP 支持 OpenCV 允许的畸变参数长度，并处理无效标定与恢复；增加合成几何回归和无硬件 ROS 图像/TF 检查。
- 当时建立结构总说明并保留原 README，因重复内容逐步增加，现由根目录三文档取代。

旧记录的验证表列出 17 项姿态 gtest 加 1 项检测 gtest，以及无硬件 ROS 测试图/调试开关/标定恢复；同一旧文档摘要中存在“17 项合计”的不一致表述，此处按明细保留为历史记录。它们没有证明真实 ±30° 精度或实车控制精度。

## 2026-10-26～27：独立自瞄与 RoboRTS 接入

以下来自旧文档记录，未在本次整理中重新进行当时的硬件实验：

- 10-26 建立本机构建/环境脚本、独立自瞄 launch 和简化相机 TF；当时 9 个视觉包编译并做虚拟图像检查。
- 10-27 将真实通信统一到 RoboRTS，补 ROS 2 参数、launch、消息依赖、best-effort QoS、TF 时间补偿与控制发送开关；当时构建范围扩为 12 包。
- PTY 回归覆盖 AA/CRC、分段接收、角度单位、0x0306 控制帧和无效值拒绝。
- 旧硬件记录称原生 USB CDC 采集到姿态、图像与 TF；当时使用 `enable_control=false`。该历史记录不能覆盖当前 YAML 为 true 的实际值，也不能证明后续算法和当前设备已经联调。
- 无单独日期的图像查看/只读诊断工具记录保留为工具历史，不根据文件修改时间补造日期。

## 2026-10-25 及更早来源

旧 read.md 记录初始导入提交为 `747f55b`（Initial import）。后续本地工作区修改未在这里补造提交号。

导入前 FYT 文档提到自动微分 EKF、粒子滤波工具、定时器解算、手动补偿及 PnP/BA 重构；其他分支记录包含 Livox 发布机制、MID360 配置、旧行为树策略、FAST-LIO/Point-LIO 与 Nav2 移植。这些是来源历史，未明确日期的条目不视为本机新增功能，未提供的打符模块也不会因更新记录存在而可运行。

## 历史分析的待复核事项

旧 ROS 集成报告与跟踪/弹道报告是静态分析。依赖与路径修复已经覆盖其中一部分环境问题，但没有执行全面算法整改。下列信息集中保留供后续专项评审，避免删除旧报告后丢失问题线索：

| 主题 | 保留的线索与当前边界 |
| --- | --- |
| 补偿参数 | 当前 YAML 与代码的 compensator/angle_offset 键名不一致，手动表格式也不同；read 中已说明实际状态 |
| EKF 数值 | 历史报告指出 Q 噪声项引用、R 近零、非 Joseph 协方差更新、半径钳位后协方差一致性等问题；需要数值回归确认影响 |
| 角度边界 | 历史报告指出跨 ±π 的角度差、归一化与低通顺序问题；方向诊断测试不覆盖所有云台控制边界 |
| 时间与预测 | 历史报告指出 dt 为零/倒退、延迟重算与选板一致性；需要回放/异常时间戳专项测试 |
| 非法数值 | 历史报告指出 asin 输入范围、非有限量与索引转换；串口 NaN 拒绝测试不能代替上游算法的数值验证 |
| 跟踪策略 | 当前为单目标；TEMP_LOST 允许预测。备用 Target 订阅未完整启用，不能描述为双目标融合 |
| 比赛集成 | 默认仅云台；裁判状态、robot_hp/game_robot_hp 等话题和底盘模块需按当前策略核对 |
| 实物与标定 | 内外参准确性、左右标签、真实 1 号分类、远距离/反光/斜视大板误判仍需真实样本 |
| 未提供模块 | Rune/英雄专用解算/旧视频节点为预留或旧入口引用，不能当作完整现成功能 |

上表中的历史数值分析没有在本轮文档整理中逐项复现；应先验证再作为修复任务，不能把它们写成已解决或全部已确认的缺陷。

<a id="upstream"></a>
## 第三方版本历史索引

以下 8 份上游 CHANGELOG 保留原位，版本日期是上游发布时间，不是本机修改日期；无需将每次上游发布复制到本地日志。

| 日志 | 对应模块 |
| --- | --- |
| [joint_state_publisher](pb2025_robot_description/joint_state_publisher/joint_state_publisher/CHANGELOG.rst) | 关节状态发布器 |
| [joint_state_publisher_gui](pb2025_robot_description/joint_state_publisher/joint_state_publisher_gui/CHANGELOG.rst) | 关节 GUI |
| [Livox](pb_sentry/rm_driver/livox_ros_driver2/src/CHANGELOG.md) | 雷达驱动 |
| [costmap_converter](pb_sentry/rm_navigation/costmap_converter/costmap_converter/CHANGELOG.rst) | 代价地图转换 |
| [costmap_converter_msgs](pb_sentry/rm_navigation/costmap_converter/costmap_converter_msgs/CHANGELOG.rst) | 转换器消息 |
| [TEB](pb_sentry/rm_navigation/teb_local_planner/teb_local_planner/CHANGELOG.rst) | TEB 局部规划 |
| [IMU 互补滤波](pb_sentry/rm_perception/imu_complementary_filter/CHANGELOG.rst) | IMU 滤波 |
| [pointcloud_to_laserscan](pb_sentry/rm_perception/pointcloud_to_laserscan/CHANGELOG.rst) | 点云与扫描转换 |

今后每条本地修改记录注明：日期、实际改变、原因、执行过的检查及未验证范围。运行命令在 read 中维护，避免日志再次长成另一份运行教程。
