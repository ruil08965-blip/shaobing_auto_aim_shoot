# 27赛季协议 0x0003 机器人血量数据（24 字节）
uint16 ally_1_robot_hp      # 己方1号重装机器人血量
uint16 reserved             # 保留位
uint16 ally_3_robot_hp      # 己方3号步兵机器人血量
uint16 ally_4_robot_hp      # 己方4号步兵机器人血量
int16 damage_difference     # 己方全队总伤害与对方全队总伤害之差
uint16 ally_7_robot_hp      # 己方7号哨兵机器人血量
uint16 ally_outpost_hp      # 己方R前哨血量（历史字段名，语义为 R 前哨）
uint16 ally_base_hp         # 己方基地血量
uint16 ally_outpost_b_hp    # 己方B前哨血量
uint16 enemy_base_hp        # 对方基地血量
uint16 ally_control_degree  # 己方累计控制度
uint16 enemy_control_degree # 对方累计控制度
