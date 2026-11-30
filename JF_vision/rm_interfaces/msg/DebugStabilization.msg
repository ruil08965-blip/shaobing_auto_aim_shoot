# 阶段1 稳定化诊断：每帧角点质量门与 PnP 连续性汇总；有订阅者才发布。
std_msgs/Header header
bool corner_gate_enabled
bool pnp_continuity_enabled
uint32 gate_valid
uint32 gate_suspect
uint32 gate_invalid
uint32 gate_no_history
uint32 gate_ambiguous
# 进入 PnP 的候选数与本帧实际发布的位姿数。
uint32 pnp_inputs
uint32 pnp_outputs
# 被位姿连续性门拒绝的目标数（本帧不发布其位姿）。
uint32 continuity_rejected
# 阶段3角点滤波汇总：滤波帧数、透传帧数、回退/重置帧数。
bool corner_filter_enabled
uint32 filter_applied
uint32 filter_passthrough
uint32 filter_reset
uint32 filter_fallback
StabilizationTarget[] targets
