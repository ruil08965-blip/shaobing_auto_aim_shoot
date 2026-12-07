# 27赛季协议 0x0001 比赛状态数据（11 字节，固定 1Hz 发送）
# 常量名沿用历史命名，行尾注释为协议原文语义
uint8 READY = 0          # 未开始比赛
uint8 PREPARATION = 1    # 准备阶段
uint8 INITIALIZE = 2     # 十五秒裁判系统自检阶段
uint8 FIVE_SEC_CD = 3    # 五秒倒计时
uint8 GAME = 4           # 比赛中
uint8 END = 5            # 比赛结算中
uint8 game_status        # bit 4-7 当前比赛阶段
uint16 remaining_time    # 当前阶段剩余时间，单位秒
