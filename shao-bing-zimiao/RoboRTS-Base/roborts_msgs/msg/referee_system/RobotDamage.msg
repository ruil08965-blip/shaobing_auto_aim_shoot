# 27赛季协议 0x0206 伤害状态数据（7 字节，伤害发生后即时发送）
uint8 ARMOR = 0              # 装甲模块被弹丸攻击导致扣血
uint8 ARMOR_OFFLINE = 1      # 装甲模块离线导致扣血
uint8 CAPACITOR_OFFLINE = 2  # 超级电容管理模块离线导致扣血
uint8 OBSTACLE_COLLISION = 5 # 装甲模块受到撞击导致扣血
uint8 damage_type            # bit 4-7 血量变化类型

uint8 damage_source          # bit 0-3 装甲模块或测速模块 ID；其他扣血原因时为 0

uint16 hit_sequence          # 命中事件序号，每发命中后递增 1
int16 hit_position_x         # 命中位置 x 坐标，单位 mm，以装甲检测面左下角为原点
int16 hit_position_y         # 命中位置 y 坐标，单位 mm
