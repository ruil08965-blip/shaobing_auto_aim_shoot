# 目标跟踪与弹道解算分析（armor_solver）

## 1. 滤波器结构
**EKF（一阶），无 UKF/粒子滤波**。`rm_utils/.../extended_kalman_filter.hpp:37`，雅可比用 `ceres::Jet` 自动微分（同文件 70-113）。
维度 `X_N=10, Z_N=4`（`motion_model.hpp:32`）。状态 `x=[xc,vx,yc,vy,zc,vz,yaw,v_yaw,r,d_zc]`（`armor_solver_node.cpp:46-48`）：机器人中心位置/速度、**被观测那块的装甲板 yaw**（非车体朝向）、yaw 角速度、板到中心半径 r、双板对的高度偏移 d_zc。测量 `z=[xa,ya,za,yaw_a]`（装甲板位置+yaw）。`P0=I`（node.cpp:103-105）量纲混杂（m²/rad² 同为 1），是强假设。

## 2. 运动模型
`Predict`（`motion_model.hpp:34-69`）：**匀速**，无加速度状态。`x1[0]+=x0[1]dt`、`z,y` 同构，`yaw+=v_yaw·dt`。三模式：CONSTANT_ROTATION 时把 vx,vy,vz **乘 0**（:52-54）。Q（node.cpp:61-86）按离散白噪声加速度：`q_xx=t⁴σ²/4, q_xvx=t³σ²/2, q_vxvx=t²σ²`，块对角；σ 由 yaml 给（x=y=z=0.05, yaw=5, r=80）。dt=0.02 时 Q 位置项 ~2e-9，R ~2e-3 → **滤波器几乎完全信任匀速模型**，机动时滞后，P 易收缩到很小。
**确定 bug**：node.cpp:66 z 行用了 `x`(σ_x) 而非 `z`；:67 `q_yaw_vyaw` 用 `x`(0.05) 而非 `yaw`(5) → 交叉项小 100 倍（yaml 中 x=y=z 只掩盖了前者）。

## 3. 观测模型
`z0=xc-r·cos(yaw), z1=yc-r·sin(yaw), z2=zc+d_zc, z3=yaw`（`motion_model.hpp:71-79`），与 `getArmorPositionFromState`（`armor_tracker.cpp:258-265`）对偶；注意测的是**装甲板**位置而非中心，这是 r、yaw 可辨识的来源。H 由自动微分得到（EKF:99-106）。`R=diag(r_x|z0|, r_y|z1|, r_z|z2|, r_yaw)`（node.cpp:92-101，r_x=4e-4…5e-3）——**R 随观测量模长变化**，z0→0 时 R_x→0，`H P Hᵀ+R` 有趋于病态的风险。更新为标准 `x⁺=x⁻+K(z-z⁻), P⁺=(I-KH)P⁻`（EKF:109-111，**非 Joseph 形式**，不保证对称正定）。匹配门限 0.5 m / 1.0 rad（yaml:20-21）。

## 4. 跟踪管理
**单目标，无 TrackManager、无匈牙利匹配**（全节点仅一个 Tracker，node.cpp:41）。`tracked_id = 装甲板 number 字符串`（armor_tracker.cpp:65），靠字符串相等 + 预测位置最近关联（:93-119），不是真正的数字 ID 分配。状态机（:152-184）：DETECTING 连续 `detect_count_ > tracking_thres`（yaml=2，严格大于即 3 帧）→TRACKING；**DETECTING 中任一帧不匹配立即 LOST**（:160-163）；TRACKING 掉帧→TEMP_LOST，累计 `lost_thres=int(lost_time_thres/dt)`（yaml 1.0 s/20 ms→50，严格大于≈51 帧≈1 s）后 LOST；LOST 下一帧重新 `init`（node.cpp:377-379）。跳板用 `handleArmorJump`（:206-244）。**TEMP_LOST 期间仍发布 tracking=true 并按匀速外推**（node.cpp:398-400），存在对"幽灵目标"开火的窗口。

## 5. 弹道解算（armor_solver.cpp）
- **重力：有**。`compensate` 迭代求 pitch（`trajectory_compensator.cpp:19-48`）：θ=atan2(h_iter,d)，y=vt·sinθ-½gt²，|Δh|<0.01 或 20 次退出，失败则保留原角（armor_solver.cpp:292-294）。Ideal 也含重力项（:66），只是无阻力。
- **阻力：代码有、配置无效**。`ResistanceCompensator` 用 t=(e^{rx}-1)/(rv·cosθ)（:78-84），但 yaml `compenstator_type:"ideal"` 且 resistance=0.092 未被使用。
- **提前量**：`dt=(now-stamp)+flying_time+prediction_delay`，位置与 yaw 线性外推（:95-101）。飞行时间用**未补偿**视线角 atan2(z,dist)（:70-76），与最终 pitch 不自洽、且不与补偿/选板迭代。两延迟在 yaml 均为 0。
- **选板**：`getArmorPositions` 按 n 块生成（:216-241，4 板 r1/r2 与 d_zc/d_za 交替）；`selectBestArmor` 用几何扇区 `decision_angle+π/n-θ`，θ=±side_angle，|v_yaw|<min_switching_v_yaw 时置 0 防抖（:243-282）。
- 开火判据 `isOnTarget`：容差 atan2(w/2,d)，下限 1°（:196-214）。

## 6. 低通滤波
`low_pass_filter.hpp:3-48`：一阶 IIR `y←α·y_new+(1-α)·y_old`，只滤最终 yaw/pitch（度）。α 默认 0.1（armor_solver.cpp:46；**配置里无 `filter.alpha`**，虽 git 5749af4 称"用参数改 alpha"，实际恒为 0.1）。等效滞后 ~9 个控制周期（250 Hz→36 ms），作用是压云台抖动；`interrupted` 位在无目标时置 1（:308-310）→ 下次 update 直接同步，避免重捕获迟滞。问题：滞后直接转化为瞄准超前量误差，且滤波在归一化之后（见下）。

## 7. 可疑问题
**确定的问题**
1. node.cpp:66-67 Q 用错 σ²（z 行、yaw 交叉项），调参语义与实现不符。
2. armor_solver.cpp:49 读 `solver.angle_offset`，yaml 只有 `solver.pitch_offset`（yaml:37）→ 手动补偿整表不加载；且 `parseStr` 要求 6 个数（manual_compensator.cpp:24,85）而 yaml 每条 5 个 → 即使 key 对上仍全部解析失败，只在启动打一条 WARN。
3. armor_solver.cpp:208-209 `isOnTarget` 直接相减未做角度归一化（:180 只归一化了 cmd_yaw 本身）→ 瞄准方向跨 ±180° 时 |Δ|≈2π，**边界方向永不发弹**。:185-186 `yaw_diff/pitch_diff` 同样未归一化 → 控制器绕远路。
4. armor_solver.cpp:187-189 滤波在归一化之后、结果未再 normalize → 输出 yaw 可越界 ±180°，且 `yaw_diff`（滤波前）与 `yaw`（滤波后）不同源。
5. armor_solver.cpp:122 fire_advice/distance 在 switch 前算，而 :137-155 当 controller_delay_≠0 时会平移目标重算 armor_positions，却沿用旧 `idx`、旧 yaw/pitch/distance → 决策与指令不一致。
6. armor_tracker.cpp:143-149 半径钳位只改 state、不改 P → state 被硬重置而协方差继续演化，典型协方差失配/发散源。
7. armor_solver_node.cpp:382 `static_cast<int>(lost_time_thres_/dt_)`：dt_=0（重复时间戳）除零得 inf，转 int 是 UB；dt_ 无 >0 校验，dt_<0 时 F 反向外推而 Q 仍为平方正值。
8. armor_solver.cpp:264 `asin(R(0,1))` 未 clamp，|·|>1 时 NaN → :280 `static_cast<int>(NaN)` 为 UB，`at(idx)` 抛 out_of_range（被 node.cpp:236 兜住，表现为不发指令）。
9. 配置缺失：yaml 无 `sigma2_q_d_zc / shooting_range_* / min_switching_v_yaw / filter.alpha`，全部静默用代码默认值。

**设计取舍（非 bug）**
- r=0.26 初值（armor_tracker.cpp:196）、r∈[0.12,0.4] 钳位、`|z|>2` 过滤（node.cpp:361-366）都是硬编码经验值。
- 把 vx,vy,vz 在转移里乘 0（outpost 模式）→ 线速度恒为 0 且 F 该行全 0，速度不可恢复；outpost 被推动则无提前量。
- r、d_zc 入状态 + z3 直接测 yaw，使 v_yaw 仅靠 r·cos(yaw) 弱耦合，可观测性差；单帧不匹配即 LOST 是激进取舍（靠重初始化恢复）。
- 无多目标/ID 重识别，number 分类跳变只能靠 TEMP_LOST→LOST→重初始化恢复。
- TEMP_LOST 仍允许开火、TRACKING_CENTER 恒 `fire_advice=true`（:169）都是有意的开火策略。
