# 27赛季协议 0x020D 哨兵自主决策信息同步（14 字节，uint32 + uint16 + uint64）
uint32 allowed_fire_count            # bit 0-10   除远程兑换外，哨兵成功兑换的允许发弹量
uint8 remote_fire_exchange_count     # bit 11-14  成功远程兑换允许发弹量的次数
uint8 remote_health_exchange_count   # bit 15-18  成功远程兑换血量的次数
bool can_confirm_free_revive         # bit 19     是否可确认免费复活
bool can_exchange_immediate_revive   # bit 20     是否可兑换立即复活
uint16 immediate_revive_cost         # bit 21-30  兑换立即复活所需金币数
bool reserved                        # bit 31     保留

bool is_out_of_combat                # bit 0      哨兵当前是否处于脱战状态
uint16 team_17mm_fire_remaining      # bit 1-11   队伍 17mm 允许发弹量剩余可兑换数
uint8 posture                        # bit 12-13  1 进攻 2 防御 3 移动
bool rune_can_activate               # bit 14     己方能量机关当前是否可激活
bool posture_enhanced                # bit 15     哨兵当前姿态是否强化

uint8 attack_posture_remain_time     # bit 0-7    进攻姿态弱化前剩余可持续时长，秒
uint8 defense_posture_remain_time    # bit 8-15   防御姿态弱化前剩余可持续时长，秒
uint8 move_posture_remain_time       # bit 16-23  移动姿态弱化前剩余可持续时长，秒
uint16 enhanced_attack_remain_time   # bit 32-39  强化进攻姿态剩余可持续时长，秒
uint16 enhanced_defense_remain_time  # bit 40-47  强化防御姿态剩余可持续时长，秒
uint16 enhanced_move_remain_time     # bit 48-55  强化移动姿态剩余可持续时长，秒
