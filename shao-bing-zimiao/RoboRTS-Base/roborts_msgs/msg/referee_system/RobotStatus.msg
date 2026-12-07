# 27赛季协议 0x0201 机器人性能体系数据（17 字节）
uint8 robot_id 
uint8 robot_level 
uint16 current_hp 
uint16 maximum_hp 
uint16 shooter_barrel_cooling_value 
uint16 shooter_barrel_heat_limit 
uint16 chassis_power_limit 
float32 bullet_speed_limit       # 射击初速度上限，单位 m/s
bool power_management_gimbal_output
bool power_management_chassis_output
bool power_management_shooter_output
