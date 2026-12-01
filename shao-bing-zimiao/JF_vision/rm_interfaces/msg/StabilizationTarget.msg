# 阶段1 稳定化诊断：单个候选的角点质量门状态与原始四角。
string number
uint8 VALID=0
uint8 SUSPECT=1
uint8 INVALID=2
uint8 status
# CornerGateReason 位组合（NO_HISTORY..CENTER_JUMP，见 corner_gate.hpp）。
uint32 reason_bits
bool history_used
bool ambiguous
# 该候选是否进入本帧 PnP 输入（由 suspect_policy 决定）。
bool used_in_pose
float64 track_age
float64 corner_residual_ratio
float64 edge_change_ratio
float64 area_change_ratio
float64 center_error
# 原始检测四角，顺序 BL/TL/TR/BR 的 x,y 交替，共 8 个浮点。
float32[8] raw_corners
# 阶段3：滤波后、实际送 PnP 的四角（与 raw_corners 同序），用于离线对比抖动。
float32[8] used_corners
# 阶段3角点滤波诊断：本帧是否滤波、是否回退/重置、平滑系数与滞后。
bool filtered
bool filter_reset
bool filter_fallback
float64 filter_alpha
float64 filter_lag_px
float64 filter_track_age
