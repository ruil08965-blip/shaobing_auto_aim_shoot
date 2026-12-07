# 27赛季协议 0x0101 的区域状态便捷视图
uint8 ZONE_NOT_ACTIVE = 0
uint8 ZONE_ALLY = 1
uint8 ZONE_ENEMY = 2
uint8 ZONE_BOTH = 3
uint8 ZONE_NOT_CONTROLLED = 4

uint8 ZONE_SUPPLY = 1
uint8 ZONE_R_HIGHLAND = 2
uint8 ZONE_B_HIGHLAND = 3
uint8 ZONE_CENTER = 4
uint8 ZONE_R_OUTPOST = 5
uint8 ZONE_B_OUTPOST = 6

uint8 zone_id      # 区域编号，取值为上面 ZONE_* 常量
uint8 activation   # 激活状态：0 未激活 1 己方 2 对方 3 双方 4 未控制该阵地
bool active        # activation != ZONE_NOT_ACTIVE 的便捷字段
uint8 control      # 控制状态：0 中立 1 己方 2 对方
