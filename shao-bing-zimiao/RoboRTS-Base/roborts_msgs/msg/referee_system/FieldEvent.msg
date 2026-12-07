# 27赛季协议 0x0101 场地事件数据（8 字节，固定 1Hz 发送）
# 位定义与协议表 1-9 一一对应；激活状态中 4 表示"未控制该阵地时发送"
uint32 event_data              # 原始位域 1
uint32 event_data_2            # 原始位域 2

uint8 ally_supply_zone         # bit 0      己方补给区激活状态（RMUC/RMUL 共用）
uint8 small_rune_state         # bit 1-2    己方小能量机关：0 未激活 1 已激活 2 正在激活
uint8 big_rune_state           # bit 3-4    己方大能量机关：0 未激活 1 已激活 2 正在激活
uint8 r_fortress_buff          # bit 5-7    R 堡垒增益点激活状态
uint8 b_fortress_buff          # bit 8-10   B 堡垒增益点激活状态
uint8 r_base_buff              # bit 11-13  R 基地增益点激活状态
uint8 b_base_buff              # bit 14-16  B 基地增益点激活状态
uint8 highland_buff            # bit 17     己方制高点增益点激活状态
uint8 r_center_highland_buff   # bit 18-19  R 中央高地增益点激活状态
uint8 b_center_highland_buff   # bit 20-21  B 中央高地增益点激活状态
uint8 r_outpost_buff           # bit 22-24  R 前哨增益点激活状态
uint8 b_outpost_buff           # bit 25-27  B 前哨增益点激活状态
uint8 r_outpost_control        # bit 28-29  R 前哨阵地控制：0 完全 1 临时 2 未控制
uint8 b_outpost_control        # bit 30-31  B 前哨阵地控制：0 完全 1 临时 2 未控制

uint8 r_base_control           # bit 0-1    R 基地阵地控制：0 完全 1 临时 2 未控制
uint8 b_base_control           # bit 2-3    B 基地阵地控制：0 完全 1 临时 2 未控制
uint16 enemy_dart_hit_time     # bit 4-12   对方飞镖最后一次击中前哨/基地的时间，单位秒
uint8 enemy_dart_hit_target    # bit 13-15  对方飞镖最后击中的目标编号
uint8 r_highland_zone          # bit 16-17  R 高地控制区（兼增益点）激活状态（仅 RMUL）
uint8 r_highland_control       # bit 18-19  R 高地控制区控制状态（仅 RMUL）
uint8 b_highland_zone          # bit 20-21  B 高地控制区（兼增益点）激活状态（仅 RMUL）
uint8 b_highland_control       # bit 22-23  B 高地控制区控制状态（仅 RMUL）
uint8 center_zone              # bit 24-25  中央控制区（兼增益点）激活状态（仅 RMUL）
uint8 center_control           # bit 26-27  中央控制区控制状态（仅 RMUL）
