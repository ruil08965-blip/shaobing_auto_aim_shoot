# One solver update, timestamped with the original Armors measurement time.
std_msgs/Header header
uint8 NO_INPUT=0
uint8 INITIALIZING=1
uint8 CONFIRMING=2
uint8 MATCHED=3
uint8 NO_SAME_ID=4
uint8 POSITION_GATE=5
uint8 YAW_GATE=6
uint8 ARMOR_JUMP=7
uint8 INVALID_TIME=8
uint8 GAP_RESET=9
uint8 TF_ERROR=10
uint8 INPUT_FILTERED=11
uint8 TIMEOUT=12
uint8 INNOVATION_GATE=13
uint8 reason
# Tracker state: LOST=0, DETECTING=1, TRACKING=2, TEMP_LOST=3.
uint8 state
uint32 input_armors
uint32 valid_armors
uint32 rejected_type
uint32 rejected_height
uint32 rejected_invalid
bool measurement_matched
bool resumed
bool prediction_only
# Residual/age fields use -1 when unavailable, never NaN or infinity.
float64 dt
float64 since_last_match
float64 position_residual
float64 yaw_residual
# NIS 门控诊断：未启用或不可用时为 -1，绝不输出 NaN。
float64 nis
