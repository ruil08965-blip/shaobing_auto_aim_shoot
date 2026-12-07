/****************************************************************************
 *  Copyright (C) 2019 RoboMaster.
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of 
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program. If not, see <http://www.gnu.org/licenses/>.
 ***************************************************************************/
#ifndef ROBORTS_SDK_PROTOCOL_CONTENT_H
#define ROBORTS_SDK_PROTOCOL_CONTENT_H
#include <stdint.h>
namespace roborts_sdk {

#pragma pack(push, 1)
//DEVICE_ADDRESS
#define MANIFOLD2_ADDRESS              (0x00u)
#define CHASSIS_ADDRESS                (0X01u)
#define GIMBAL_ADDRESS                 (0X02u)
#define MANIFOLD1_ADDRESS              (0x03u)
#define BROADCAST_ADDRESS              (0Xffu)

//CMD_SET                            
#define UNIVERSAL_CMD_SET              (0x00u)
#define REFEREE_SEND_CMD_SET           (0x01u)
#define CHASSIS_CMD_SET                (0x02u)
#define GIMBAL_CMD_SET                 (0x03u)
#define COMPATIBLE_CMD_SET             (0x04u)


#define REFEREE_GAME_CMD_SET           (0x40u)
#define REFEREE_BATTLEFIELD_CMD_SET    (0x41u)
#define REFEREE_ROBOT_CMD_SET          (0x42u)
#define REFEREE_RECEIVE_CMD_SET        (0x43u)

#define TEST_CMD_SET                   (0xFFu)

/*----------------------------UNIVERSAL_CMD_SET--- 0x00 ---------------------*/
/*
 *  cmd_set:  UNIVERSAL_CMD_SET
 *  cmd_id:   CMD_HEARTBEAT
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: CHASSIS_ADDRESS/GIMBAL_ADDRESS
 *  msg_type: cmd_heartbeat
 *  session:  no ack
 */
#define CMD_HEARTBEAT                  (0x01u)
typedef struct{
  uint32_t heartbeat;
} cmd_heartbeat;

/*
 *  cmd_set:  UNIVERSAL_CMD_SET
 *  cmd_id:   CMD_REPORT_VERSION
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: CHASSIS_ADDRESS/GIMBAL_ADDRESS
 *  msg_type: cmd_version_id
 *  session:  need ack
 *  ack_type: cmd_version_id
 */
#define CMD_REPORT_VERSION             (0X02u)
typedef struct
{
  uint32_t version_id;
} cmd_version_id;

/*-----------------------------REFEREE_SEND_CMD--- 0x01 ---------------------*/
//// TODO: Deprecated
//#define CMD_REFEREE_SEND_DATA               (0X01u)
//typedef struct
//{
//  uint16_t cmd = 0x0103u;
//  uint8_t supply_projectile_id;
//  uint8_t supply_robot_id;
//  uint8_t supply_num;
//} cmd_supply_projectile_booking;

// TODO: NOT IMPLEMENT
/*--------------------------REFEREE_SEND_CMD----0x01-------------------------*/
/*--------------------------REFEREE_RECV_CMD--- 0x43-------------------------*/
/*  Define your own protocol for comm between different robots here*/
/*    typedef __packed struct
/*    {
/*        uint16_t cmd;
/*        uint16_t sender_robot_id;
/*        uint16_t receiver_robot_id;
/*        CertainType data;
/*    } ext_robot_comm_t;
 */

/*-----------------------------CHASSIS_CMD_SET---- 0x02 ---------------------*/
/*
 *  cmd_set:  CHASSIS_CMD_SET
 *  cmd_id:   CMD_PUSH_CHASSIS_INFO
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_chassis_info
 *  session:  no ack
 */
#define CMD_PUSH_CHASSIS_INFO          (0X01u)
typedef struct {
  int16_t gyro_angle;
  int16_t gyro_rate;
  int32_t position_x_mm;
  int32_t position_y_mm;
  int16_t angle_deg;
  int16_t v_x_mm;
  int16_t v_y_mm;
} cmd_chassis_info;

/*
 *  cmd_set:  CHASSIS_CMD_SET
 *  cmd_id:   CMD_SET_CHASSIS_SPEED
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: CHASSIS_ADDRESS
 *  msg_type: cmd_chassis_speed
 *  session:  no ack
 */
#define CMD_SET_CHASSIS_SPEED          (0X03u)
typedef struct {
  int16_t vx;
  int16_t vy;
  int16_t vw;
  int16_t rotate_x_offset;
  int16_t rotate_y_offset;
} cmd_chassis_speed;

/*
 *  cmd_set:  CHASSIS_CMD_SET
 *  cmd_id:   CMD_GET_CHASSIS_PARAM
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_chassis_param
 *  session:  no ack
 */
// TODO NOT IMPLEMENT
#define CMD_GET_CHASSIS_PARAM          (0X04u)
typedef struct {
  uint16_t wheel_perimeter;
  uint16_t wheel_track;
  uint16_t wheel_base;
  int16_t gimbal_x_offset;
  int16_t gimbal_y_offset;
} cmd_chassis_param;

/*
 *  cmd_set:  CHASSIS_CMD_SET
 *  cmd_id:   CMD_SET_CHASSIS_SPD_ACC
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: CHASSIS_ADDRESS
 *  msg_type: cmd_chassis_spd_acc
 *  session:  no ack
 */
#define CMD_SET_CHASSIS_SPD_ACC        (0X05u)
typedef struct {
  int16_t vx;
  int16_t vy;
  int16_t vw;
  int16_t ax;
  int16_t ay;
  int16_t wz;
  int16_t rotate_x_offset;
  int16_t rotate_y_offset;
} cmd_chassis_spd_acc;

#define CMD_SET_CHASSIS_SPEED_XY          (0X06u)
typedef struct {
  int16_t vx;
  int16_t vy;
} cmd_chassis_speed_xy;

#define CMD_SET_CHASSIS_SPEED_W          (0X07u)
typedef struct {
  int16_t vw;
} cmd_chassis_speed_w;
/*-----------------------------GIMBAL_CMD_SET---- 0x03 ---------------------*/
/*
 *  cmd_set:  GIMBAL_CMD_SET
 *  cmd_id:   CMD_PUSH_GIMBAL_INFO
 *  sender:   GIMBAL_ADDRESS
 *  receiver: BROADCAST_ADDRESS
 *  msg_type: cmd_gimbal_info
 *  session:  no ack
 */
#define CMD_PUSH_GIMBAL_INFO           (0X01u)
typedef struct {
  // uint8_t mode;
  // int16_t pitch_ecd_angle;
  int16_t yaw_ecd_angle;
  int16_t pitch_gyro_angle;
  int16_t yaw_gyro_angle;
  // int16_t yaw_rate;
  // int16_t pitch_rate;
} cmd_gimbal_info;

/*
 *  cmd_set:  GIMBAL_CMD_SET
 *  cmd_id:   CMD_PUSH_GIMBAL_INFO
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: GIMBAL_ADDRESS
 *  msg_type: gimbal_mode_e
 *  session:  no ack
 */
// Deprecated Command
//#define CMD_SET_GIMBAL_MODE            (0X02u)
//typedef enum: uint8_t {
//  CODE_CONTROL,
//  GYRO_CONTROL,
//  G_MODE_MAX_NUM,
//} gimbal_mode_e;

/*
 *  cmd_set:  GIMBAL_CMD_SET
 *  cmd_id:   CMD_SET_GIMBAL_ANGLE
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: GIMBAL_ADDRESS
 *  msg_type: cmd_gimbal_angle
 *  session:  no ack
 */
#define CMD_SET_GIMBAL_ANGLE           (0x03u)
typedef struct{
  union{
    uint8_t flag;
    struct {
      uint8_t yaw_mode:   1;//0 means absolute, 1 means relative;
      uint8_t pitch_mode: 1;
    } bit;
  } ctrl;
  int16_t pitch;
  int16_t yaw;
}cmd_gimbal_angle;


/*
 *  cmd_set:  GIMBAL_CMD_SET
 *  cmd_id:   CMD_SET_FRIC_WHEEL_SPEED
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: GIMBAL_ADDRESS
 *  msg_type: cmd_fric_wheel_speed
 *  session:  no ack
 */
#define CMD_SET_FRIC_WHEEL_SPEED       (0X04u)
typedef struct{
  uint16_t left;
  uint16_t right;
} cmd_fric_wheel_speed;

/*
 *  cmd_set:  GIMBAL_CMD_SET
 *  cmd_id:   CMD_SET_SHOOT_INFO
 *  sender:   MANIFOLD2_ADDRESS
 *  receiver: GIMBAL_ADDRESS
 *  msg_type: cmd_shoot_info
 *  session:  no ack
 */
#define CMD_SET_SHOOT_INFO             (0x05u)
typedef enum: uint8_t {
  SHOOT_STOP = 0,
  SHOOT_ONCE,
  SHOOT_CONTINUOUS,
} shoot_cmd_e;

typedef struct {
  uint8_t shoot_cmd; // shoot_cmd_e
  uint32_t shoot_add_num;
  uint16_t shoot_freq;
} cmd_shoot_info;


#define CMD_SET_GIMBAL_CMD           (0x06u)
typedef struct
{
  int16_t pitch;
  int16_t yaw;
  int16_t yaw_diff;
  int16_t pitch_diff;
  int16_t distance;
  uint8_t fire_advice;
}cmd_gimbal_cmd;

#define CMD_SET_TARGET           (0x07u)
typedef struct
{
  union{
    uint8_t flag;
    struct {
      uint8_t tracking :2;
      uint8_t id : 3;       
      uint8_t armors_num : 3; 
    } bit;
  } ctrl; 
  float x; 
  float y; 
  float z; 
  float yaw; 
  float vx; 
  float vy; 
  float vz; 
  float v_yaw; 
  float radius_1; 
  float radius_2; 
  float d_za; 
  float d_zc;
  float yaw_diff;
  float position_diff;
}cmd_target;

#define CMD_SET_RPY           (0x08u)
typedef struct
{
  float roll;
  float pitch;
  float yaw;
}cmd_rpy;

#define CMD_SET_AIMPOSITION           (0x09u)
typedef struct
{
  float aim_x;
  float aim_y;
  float aim_z;
}cmd_aim_position;

#define CMD_TRACKER           (0x0Au)
typedef struct
{
  bool tracking;
}cmd_tracker;

#define CMD_SET_GIMBAL_VEL           (0x0Bu)
typedef struct
{
  bool stop_gimbal_scan;
  int16_t pitch_v;
  int16_t yaw_v;
}cmd_gimbal_vel;
/*------------------------COMPATIBLE_CMD_SET---- 0x04 -------------------*/
#define CMD_RC_DATA_FORWARD            (0X01u)

/*
 *  cmd_set:  COMPATIBLE_CMD_SET
 *  cmd_id:   CMD_PUSH_UWB_INFO
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_uwb_info
 *  session:  no ack
 */
#define CMD_PUSH_UWB_INFO              (0X02u)
typedef struct {
  int16_t x;
  int16_t y;
  int16_t yaw;
  int16_t distance[6];
  int16_t error;
  int16_t res;
} cmd_uwb_info;

/*------------------------REFEREE_GAME_CMD_SET---- 0x40 -------------------*/
/*
 *  cmd_set:  REFEREE_GAME_CMD_SET
 *  cmd_id:   CMD_GAME_STATUS
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_game_state
 *  session:  no ack
 */
#define CMD_GAME_STATUS            (0X01u)
typedef struct
{
  uint8_t game_type : 4;
  uint8_t game_progress : 4;
  uint16_t stage_remain_time;
  uint64_t sync_timestamp;
} cmd_game_status;

/*
 *  cmd_set:  REFEREE_GAME_CMD_SET
 *  cmd_id:   CMD_GAME_RESULT
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_game_result
 *  session:  no ack
 */
#define CMD_GAME_RESULT            (0X02u)
typedef struct
{
  uint8_t winner;
} cmd_game_result;

/*
 *  cmd_set:  REFEREE_GAME_CMD_SET
 *  cmd_id:   CMD_GAME_ROBOT_HP
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_game_robot_HP
 *  session:  no ack
 */
#define CMD_GAME_ROBOT_HP          (0X03u)
typedef struct
{
  // 严格匹配27赛季官方协议 0x0003，数据段 24 字节
  uint16_t ally_1_robot_HP;       // 0-1   己方1号重装机器人血量
  uint16_t reserved;              // 2-3   保留位
  uint16_t ally_3_robot_HP;       // 4-5   己方3号步兵机器人血量
  uint16_t ally_4_robot_HP;       // 6-7   己方4号步兵机器人血量
  int16_t damage_difference;      // 8-9   己方全队总伤害与对方全队总伤害之差
  uint16_t ally_7_robot_HP;       // 10-11 己方7号哨兵机器人血量
  uint16_t outpost_R_HP;          // 12-13 己方R前哨血量
  uint16_t ally_base_HP;          // 14-15 己方基地血量
  uint16_t outpost_B_HP;          // 16-17 己方B前哨血量
  uint16_t enemy_base_HP;         // 18-19 对方基地血量
  uint16_t ally_control_degree;   // 20-21 己方累计控制度
  uint16_t enemy_control_degree;  // 22-23 对方累计控制度
} cmd_game_robot_HP;


/*
 *  cmd_set:  REFEREE_GAME_CMD_SET
 *  cmd_id:   CMD_GAME_EVENT
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_game_event
 *  session:  no ack
 *
 *  历史遗留：0x0005 场地事件在 26/27 两版官方协议中均已移除，官方对应命令为
 *  0x0101（8 字节，见 REFEREE_BATTLEFIELD_CMD_SET）。该订阅依赖下位机固件自行
 *  转发，保留仅为兼容旧固件，不作为 27 赛季数据源。
 */
#define CMD_GAME_EVENT          (0X05u)
typedef struct
{
  uint8_t F1_zone_status: 1;
  uint8_t F1_zone_buff_debuff_status: 3;
  uint8_t F2_zone_status: 1;
  uint8_t F2_zone_buff_debuff_status: 3;
  uint8_t F3_zone_status: 1;
  uint8_t F3_zone_buff_debuff_status: 3;
  uint8_t F4_zone_status: 1;
  uint8_t F4_zone_buff_debuff_status: 3;
  uint8_t F5_zone_status: 1;
  uint8_t F5_zone_buff_debuff_status: 3;
  uint8_t F6_zone_status: 1;
  uint8_t F6_zone_buff_debuff_status: 3;

  uint16_t red1_bullet_left;
  uint16_t red2_bullet_left;
  uint16_t blue1_bullet_left;
  uint16_t blue2_bullet_left;

  uint8_t lurk_mode;
  uint8_t res;
  
} cmd_game_event;

/*-------------------REFEREE_BATTLEFIELD_CMD_SET---- 0x41 -------------*/
/*
 *  cmd_set:  REFEREE_BATTLEFIELD_CMD_SET
 *  cmd_id:   CMD_FIELD_EVENT
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_field_event
 *  session:  no ack
 *  27赛季协议 0x0101 场地事件数据，固定 1Hz 发送，数据段 8 字节。
 *  bit 定义见 RefereeSystem::FieldEventCallback。
 */
#define CMD_FIELD_EVENT            (0x01u)
typedef struct
{
  uint32_t event_data;          // 0-3 场地事件位域 1
  uint32_t event_data_2;        // 4-7 场地事件位域 2
} cmd_field_event;

/*------------------------REFEREE_ROBOT_CMD---- 0x42 -------------------*/
/*
 *  cmd_set:  REFEREE_ROBOT_CMD
 *  cmd_id:   CMD_ROBOT_STATUS
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_game_robot_status
 *  session:  no ack
 */
#define CMD_ROBOT_STATUS           (0X01u)
typedef struct
{ 
  uint8_t robot_id;                          // 0     本机器人 ID
  uint8_t robot_level;                       // 1     机器人等级
  uint16_t current_HP;                       // 2-3   机器人当前血量
  uint16_t maximum_HP;                       // 4-5   机器人血量上限
  uint16_t shooter_barrel_cooling_value;     // 6-7   射击热量每秒冷却值
  uint16_t shooter_barrel_heat_limit;        // 8-9   射击热量上限
  uint16_t chassis_power_limit;              // 10-11 底盘功率上限
  float bullet_speed_limit;                  // 12-15 射击初速度上限
  uint8_t power_management_gimbal_output : 1;   // 16 bit0 gimbal 口输出
  uint8_t power_management_chassis_output : 1;  // 16 bit1 chassis 口输出
  uint8_t power_management_shooter_output : 1;  // 16 bit2 shooter 口输出
 } cmd_game_robot_status;

/*
 *  cmd_set:  REFEREE_ROBOT_CMD
 *  cmd_id:   CMD_ROBOT_POWER_HEAT
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_power_heat_data
 *  session:  no ack
 */
#define CMD_ROBOT_POWER_HEAT         (0X02u)
// 27赛季协议 0x0202，数据段 14 字节（与 26 赛季一致）
typedef struct
{
  uint16_t reserved1;       // 保留位1
  uint16_t reserved2;       // 保留位2
  float reserved3;           // 保留位3
  uint16_t buffer_energy;                // 缓冲能量（单位：J）
  uint16_t shooter_17mm_barrel_heat;    // 17mm发射机构的射击热量
  uint16_t shooter_42mm_barrel_heat;    // 42mm发射机构的射击热量
} cmd_power_heat_data;

/*
 *  cmd_set:  REFEREE_ROBOT_CMD
 *  cmd_id:   CMD_ROBOT_HURT
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_robot_hurt
 *  session:  no ack
 */
#define CMD_ROBOT_HURT                (0X06u)
typedef struct
{
  uint8_t armor_id : 4;         // 0 bit0-3  装甲模块/测速模块 ID
  uint8_t hurt_type : 4;        // 0 bit4-7  0 弹丸攻击 1 装甲离线 2 电容离线 5 撞击
  uint16_t hit_sequence;        // 1-2 命中事件序号，每发命中后递增 1
  int16_t hit_position_x;       // 3-4 命中位置 x 坐标，单位 mm
  int16_t hit_position_y;       // 5-6 命中位置 y 坐标，单位 mm
} cmd_robot_hurt;

/*
 *  cmd_set:  REFEREE_ROBOT_CMD
 *  cmd_id:   CMD_ROBOT_SHOOT
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_shoot_data
 *  session:  no ack
 */
#define CMD_ROBOT_SHOOT               (0X07u)
typedef struct
{
  uint8_t bullet_type;          // 0 弹丸类型，27赛季为枚举：1=17mm，2=42mm
  uint8_t shooter_number;       // 1 发射机构 ID：1=17mm，3=42mm
  uint8_t launching_frequency;  // 2 弹丸射速，单位 Hz
  float initial_speed;          // 3-6 弹丸初速度，单位 m/s
} cmd_shoot_data;

/*
 *  cmd_set:  REFEREE_ROBOT_CMD
 *  cmd_id:   SENTEY_INFO
 *  msg_type: sentry_info
 *  session:  no ack
 *  27赛季协议 0x020D，数据段 14 字节，按官方三段拆分为
 *  uint32 / uint16 / uint64，位定义见 RefereeSystem::RobotSentryCallback。
 */
#define SENTEY_INFO                   (0x0D)
typedef struct
{
  uint32_t sentry_info;         // 0-3
  uint16_t sentry_info_2;       // 4-5
  uint64_t sentry_info_3;       // 6-13
} sentry_info;

/*
 *  cmd_set:  REFEREE_ROBOT_CMD
 *  cmd_id:   CMD_PROJECTILE_ALLOWANCE
 *  sender:   CHASSIS_ADDRESS
 *  receiver: MANIFOLD2_ADDRESS
 *  msg_type: cmd_projectile_allowance
 *  session:  no ack
 *  27赛季协议 0x0208 允许发弹量与剩余金币数，固定 10Hz 发送，数据段 8 字节。
 */
#define CMD_PROJECTILE_ALLOWANCE      (0x08u)
typedef struct
{
  uint16_t projectile_allowance_17mm;     // 0-1 机器人自身拥有的 17mm 弹丸允许发弹量
  uint16_t projectile_allowance_42mm;     // 2-3 42mm 弹丸允许发弹量
  uint16_t remaining_gold_coin;           // 4-5 剩余金币数量
  uint16_t projectile_allowance_fortress; // 6-7 堡垒增益点提供的储备允许发弹量
} cmd_projectile_allowance;

/* 编译期长度校验：与协议数据段长度不一致会导致 Protocol::Take 静默丢帧 */
static_assert(sizeof(cmd_game_status) == 11, "0x0001 data length must be 11");
static_assert(sizeof(cmd_game_result) == 1, "0x0002 data length must be 1");
static_assert(sizeof(cmd_game_robot_HP) == 24, "0x0003 data length must be 24");
static_assert(sizeof(cmd_field_event) == 8, "0x0101 data length must be 8");
static_assert(sizeof(cmd_game_robot_status) == 17, "0x0201 data length must be 17");
static_assert(sizeof(cmd_power_heat_data) == 14, "0x0202 data length must be 14");
static_assert(sizeof(cmd_robot_hurt) == 7, "0x0206 data length must be 7");
static_assert(sizeof(cmd_shoot_data) == 7, "0x0207 data length must be 7");
static_assert(sizeof(cmd_projectile_allowance) == 8, "0x0208 data length must be 8");
static_assert(sizeof(sentry_info) == 14, "0x020D data length must be 14");

/*-----------------------------TEST_CMD---- 0xFF ---------------------*/
#define TEXT_ECHO_TRANSMIT             (0x00u)
#pragma pack(pop)
}
#endif //ROBORTS_SDK_PROTOCOL_CONTENT_H
