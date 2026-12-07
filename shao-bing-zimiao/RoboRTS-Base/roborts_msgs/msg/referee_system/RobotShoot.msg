# 27赛季协议 0x0207 实时射击数据（7 字节）
uint8 BULLET_17MM = 1
uint8 BULLET_42MM = 2
uint8 bullet_type       # 弹丸类型，27赛季为枚举值
uint8 shooter_number    # 发射机构 ID：1=17mm，3=42mm
uint8 frequency         # 弹丸射速，单位 Hz
float64 speed           # 弹丸初速度，单位 m/s
