/****************************************************************************
 *  Copyright (C) 2021 RoboMaster.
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

#include "referee_system.h"

namespace roborts_base {
RefereeSystem::RefereeSystem(std::shared_ptr<roborts_sdk::Handle> handle) :
    Module("referee",handle) {
  SDK_Init();
  ROS_Init();
}
void RefereeSystem::SDK_Init() {
  /**  Game Related  **/
  handle_->CreateSubscriber<roborts_sdk::cmd_game_status>(REFEREE_GAME_CMD_SET, CMD_GAME_STATUS,
                                                         CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                         std::bind(&RefereeSystem::GameStatusCallback,
                                                                   this,
                                                                   std::placeholders::_1));
  handle_->CreateSubscriber<roborts_sdk::cmd_game_result>(REFEREE_GAME_CMD_SET, CMD_GAME_RESULT,
                                                          CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                          std::bind(&RefereeSystem::GameResultCallback,
                                                                    this,
                                                                    std::placeholders::_1));
  handle_->CreateSubscriber<roborts_sdk::cmd_game_robot_HP>(REFEREE_GAME_CMD_SET, CMD_GAME_ROBOT_HP,
                                                                   CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                                   std::bind(&RefereeSystem::GameRobotHPCallback,
                                                                             this,
                                                                             std::placeholders::_1));
  handle_->CreateSubscriber<roborts_sdk::cmd_field_event>(REFEREE_BATTLEFIELD_CMD_SET, CMD_FIELD_EVENT,
                                                          CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                          std::bind(&RefereeSystem::FieldEventCallback,
                                                                    this,
                                                                    std::placeholders::_1));

  /** Robot Related **/
  handle_->CreateSubscriber<roborts_sdk::cmd_game_robot_status>(REFEREE_ROBOT_CMD_SET, CMD_ROBOT_STATUS,
                                                               CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                               std::bind(&RefereeSystem::RobotStatusCallback,
                                                                         this,
                                                                         std::placeholders::_1));
  handle_->CreateSubscriber<roborts_sdk::cmd_power_heat_data>(REFEREE_ROBOT_CMD_SET, CMD_ROBOT_POWER_HEAT,
                                                              CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                              std::bind(&RefereeSystem::RobotHeatCallback,
                                                                        this,
                                                                        std::placeholders::_1));
  handle_->CreateSubscriber<roborts_sdk::cmd_robot_hurt>(REFEREE_ROBOT_CMD_SET, CMD_ROBOT_HURT,
                                                         CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                         std::bind(&RefereeSystem::RobotDamageCallback,
                                                                   this,
                                                                   std::placeholders::_1));
  handle_->CreateSubscriber<roborts_sdk::cmd_shoot_data>(REFEREE_ROBOT_CMD_SET, CMD_ROBOT_SHOOT,
                                                         CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                         std::bind(&RefereeSystem::RobotShootCallback,
                                                                   this,
                                                                   std::placeholders::_1));

  handle_->CreateSubscriber<roborts_sdk::sentry_info>(REFEREE_ROBOT_CMD_SET, SENTEY_INFO,
                                                         CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
                                                         std::bind(&RefereeSystem::RobotSentryCallback,
                                                                   this,
                                                                   std::placeholders::_1));

  handle_->CreateSubscriber<roborts_sdk::cmd_projectile_allowance>(
    REFEREE_ROBOT_CMD_SET, CMD_PROJECTILE_ALLOWANCE,
    CHASSIS_ADDRESS, MANIFOLD1_ADDRESS,
    std::bind(&RefereeSystem::ProjectileAllowanceCallback, this, std::placeholders::_1));

}
void RefereeSystem::ROS_Init() {
  //ros publisher
  /**  Game Related  **/
  ros_game_status_pub_ = this->create_publisher<roborts_msgs::msg::GameStatus>("game_status", 30);
  ros_game_result_pub_ = this->create_publisher<roborts_msgs::msg::GameResult>("game_result", 30);
  ros_game_robot_hp_pub_ = this->create_publisher<roborts_msgs::msg::GameRobotHP>("game_robot_hp", 30);
  ros_game_robot_bullet_pub_ = this->create_publisher<roborts_msgs::msg::GameRobotBullet>("game_robot_bullet", 30);
  ros_game_zone_array_pub_ = this->create_publisher<roborts_msgs::msg::GameZoneArray>("game_zone_array_status", 30);
  ros_field_event_pub_ = this->create_publisher<roborts_msgs::msg::FieldEvent>("field_event", 30);

  // Robot-related publishers
  ros_robot_status_pub_ = this->create_publisher<roborts_msgs::msg::RobotStatus>("robot_status", 30);
  ros_robot_heat_pub_ = this->create_publisher<roborts_msgs::msg::RobotHeat>("robot_heat", 30);
  ros_robot_damage_pub_ = this->create_publisher<roborts_msgs::msg::RobotDamage>("robot_damage", 30);
  ros_robot_shoot_pub_ = this->create_publisher<roborts_msgs::msg::RobotShoot>("robot_shoot", 30);
  ros_robot_sentry_pub_ = this->create_publisher<roborts_msgs::msg::RobotSentryStatus>("robot_sentry", 30);

}

void RefereeSystem::GameStatusCallback(const std::shared_ptr<roborts_sdk::cmd_game_status> raw_game_status){
  roborts_msgs::msg::GameStatus game_status;
  game_status.game_status    = raw_game_status->game_progress;
  game_status.remaining_time = raw_game_status->stage_remain_time;
  ros_game_status_pub_->publish(game_status);
}

void RefereeSystem::GameResultCallback(const std::shared_ptr<roborts_sdk::cmd_game_result> raw_game_result){
  roborts_msgs::msg::GameResult game_result;
  game_result.result = raw_game_result->winner;
  ros_game_result_pub_->publish(game_result);
}

void RefereeSystem::GameRobotHPCallback(const std::shared_ptr<roborts_sdk::cmd_game_robot_HP> raw_game_robot_hp){
  roborts_msgs::msg::GameRobotHP game_robot_hp;

  // 27赛季协议 0x0003：1 号已改为重装机器人，2 号位置为保留位
  game_robot_hp.ally_1_robot_hp      = raw_game_robot_hp->ally_1_robot_HP;
  game_robot_hp.reserved             = raw_game_robot_hp->reserved;
  game_robot_hp.ally_3_robot_hp      = raw_game_robot_hp->ally_3_robot_HP;
  game_robot_hp.ally_4_robot_hp      = raw_game_robot_hp->ally_4_robot_HP;
  game_robot_hp.damage_difference    = raw_game_robot_hp->damage_difference;
  game_robot_hp.ally_7_robot_hp      = raw_game_robot_hp->ally_7_robot_HP;
  game_robot_hp.ally_outpost_hp      = raw_game_robot_hp->outpost_R_HP;
  game_robot_hp.ally_base_hp         = raw_game_robot_hp->ally_base_HP;
  game_robot_hp.ally_outpost_b_hp    = raw_game_robot_hp->outpost_B_HP;
  game_robot_hp.enemy_base_hp        = raw_game_robot_hp->enemy_base_HP;
  game_robot_hp.ally_control_degree  = raw_game_robot_hp->ally_control_degree;
  game_robot_hp.enemy_control_degree = raw_game_robot_hp->enemy_control_degree;

  ros_game_robot_hp_pub_->publish(game_robot_hp);
}

// 27赛季协议 0x0101 场地事件数据，固定 1Hz 发送
void RefereeSystem::FieldEventCallback(const std::shared_ptr<roborts_sdk::cmd_field_event> raw_field_event){
  const uint32_t e = raw_field_event->event_data;
  const uint32_t e2 = raw_field_event->event_data_2;

  roborts_msgs::msg::FieldEvent field_event;
  field_event.event_data = e;
  field_event.event_data_2 = e2;

  field_event.ally_supply_zone         = e & 0x1u;
  field_event.small_rune_state         = (e >> 1) & 0x3u;
  field_event.big_rune_state           = (e >> 3) & 0x3u;
  field_event.r_fortress_buff          = (e >> 5) & 0x7u;
  field_event.b_fortress_buff          = (e >> 8) & 0x7u;
  field_event.r_base_buff              = (e >> 11) & 0x7u;
  field_event.b_base_buff              = (e >> 14) & 0x7u;
  field_event.highland_buff            = (e >> 17) & 0x1u;
  field_event.r_center_highland_buff   = (e >> 18) & 0x3u;
  field_event.b_center_highland_buff   = (e >> 20) & 0x3u;
  field_event.r_outpost_buff           = (e >> 22) & 0x7u;
  field_event.b_outpost_buff           = (e >> 25) & 0x7u;
  field_event.r_outpost_control        = (e >> 28) & 0x3u;
  field_event.b_outpost_control        = (e >> 30) & 0x3u;

  field_event.r_base_control           = e2 & 0x3u;
  field_event.b_base_control           = (e2 >> 2) & 0x3u;
  field_event.enemy_dart_hit_time      = (e2 >> 4) & 0x1FFu;
  field_event.enemy_dart_hit_target    = (e2 >> 13) & 0x7u;
  field_event.r_highland_zone          = (e2 >> 16) & 0x3u;
  field_event.r_highland_control       = (e2 >> 18) & 0x3u;
  field_event.b_highland_zone          = (e2 >> 20) & 0x3u;
  field_event.b_highland_control       = (e2 >> 22) & 0x3u;
  field_event.center_zone              = (e2 >> 24) & 0x3u;
  field_event.center_control           = (e2 >> 26) & 0x3u;

  ros_field_event_pub_->publish(field_event);

  // 区域状态便捷视图：仅选取 RMUL 关注的关键区域
  roborts_msgs::msg::GameZoneArray zones;
  struct ZoneSource
  {
    uint8_t zone_id;
    uint8_t activation;
    uint8_t control;
  };
  const ZoneSource sources[6] = {
    {roborts_msgs::msg::GameZone::ZONE_SUPPLY, field_event.ally_supply_zone, 0},
    {roborts_msgs::msg::GameZone::ZONE_R_HIGHLAND, field_event.r_highland_zone, field_event.r_highland_control},
    {roborts_msgs::msg::GameZone::ZONE_B_HIGHLAND, field_event.b_highland_zone, field_event.b_highland_control},
    {roborts_msgs::msg::GameZone::ZONE_CENTER, field_event.center_zone, field_event.center_control},
    {roborts_msgs::msg::GameZone::ZONE_R_OUTPOST, field_event.r_outpost_buff, field_event.r_outpost_control},
    {roborts_msgs::msg::GameZone::ZONE_B_OUTPOST, field_event.b_outpost_buff, field_event.b_outpost_control},
  };
  for (size_t i = 0; i < 6; ++i) {
    zones.zone[i].zone_id = sources[i].zone_id;
    zones.zone[i].activation = sources[i].activation;
    zones.zone[i].control = sources[i].control;
    zones.zone[i].active = sources[i].activation != roborts_msgs::msg::GameZone::ZONE_NOT_ACTIVE &&
      sources[i].activation != roborts_msgs::msg::GameZone::ZONE_NOT_CONTROLLED;
  }
  ros_game_zone_array_pub_->publish(zones);
}

// 27赛季协议 0x0208 允许发弹量与剩余金币数，固定 10Hz 发送
void RefereeSystem::ProjectileAllowanceCallback(
  const std::shared_ptr<roborts_sdk::cmd_projectile_allowance> raw_projectile_allowance)
{
  roborts_msgs::msg::GameRobotBullet game_robot_bullet;
  game_robot_bullet.projectile_allowance_17mm = raw_projectile_allowance->projectile_allowance_17mm;
  game_robot_bullet.projectile_allowance_42mm = raw_projectile_allowance->projectile_allowance_42mm;
  game_robot_bullet.remaining_gold_coin = raw_projectile_allowance->remaining_gold_coin;
  game_robot_bullet.projectile_allowance_fortress = raw_projectile_allowance->projectile_allowance_fortress;
  ros_game_robot_bullet_pub_->publish(game_robot_bullet);
}

void RefereeSystem::RobotStatusCallback(const std::shared_ptr<roborts_sdk::cmd_game_robot_status> raw_robot_status){
  roborts_msgs::msg::RobotStatus robot_status;

  robot_status.robot_id = raw_robot_status->robot_id;
  robot_status.robot_level = raw_robot_status->robot_level;
  robot_status.current_hp = raw_robot_status->current_HP;
  robot_status.maximum_hp = raw_robot_status->maximum_HP;

  robot_status.shooter_barrel_cooling_value = raw_robot_status->shooter_barrel_cooling_value;
  robot_status.shooter_barrel_heat_limit = raw_robot_status->shooter_barrel_heat_limit;
  robot_status.chassis_power_limit = raw_robot_status->chassis_power_limit;
  robot_status.bullet_speed_limit = raw_robot_status->bullet_speed_limit;

  robot_status.power_management_gimbal_output = bool(raw_robot_status->power_management_gimbal_output);
  robot_status.power_management_chassis_output = bool(raw_robot_status->power_management_chassis_output);
  robot_status.power_management_shooter_output = bool(raw_robot_status->power_management_shooter_output);
  ros_robot_status_pub_->publish(robot_status);
}

// 27赛季协议 0x0202 功率热量数据，固定 10Hz 发送
void RefereeSystem::RobotHeatCallback(const std::shared_ptr<roborts_sdk::cmd_power_heat_data> raw_robot_heat){
  roborts_msgs::msg::RobotHeat robot_heat;

  robot_heat.buffer_energy = raw_robot_heat->buffer_energy;
  robot_heat.shooter_17mm_barrel_heat = raw_robot_heat->shooter_17mm_barrel_heat;
  robot_heat.shooter_42mm_barrel_heat = raw_robot_heat->shooter_42mm_barrel_heat;

  RCLCPP_DEBUG(
    this->get_logger(), "buffer_energy=%d, 17mm_heat=%d, 42mm_heat=%d",
    robot_heat.buffer_energy,
    robot_heat.shooter_17mm_barrel_heat,
    robot_heat.shooter_42mm_barrel_heat);

  ros_robot_heat_pub_->publish(robot_heat);
}

void RefereeSystem::RobotDamageCallback(const std::shared_ptr<roborts_sdk::cmd_robot_hurt> raw_robot_damage){
  roborts_msgs::msg::RobotDamage robot_damage;
  robot_damage.damage_type = raw_robot_damage->hurt_type;
  robot_damage.damage_source = raw_robot_damage->armor_id;
  robot_damage.hit_sequence = raw_robot_damage->hit_sequence;
  robot_damage.hit_position_x = raw_robot_damage->hit_position_x;
  robot_damage.hit_position_y = raw_robot_damage->hit_position_y;
  ros_robot_damage_pub_->publish(robot_damage);
}

void RefereeSystem::RobotShootCallback(const std::shared_ptr<roborts_sdk::cmd_shoot_data> raw_robot_shoot){
  roborts_msgs::msg::RobotShoot robot_shoot;
  robot_shoot.bullet_type = raw_robot_shoot->bullet_type;
  robot_shoot.shooter_number = raw_robot_shoot->shooter_number;
  robot_shoot.frequency = raw_robot_shoot->launching_frequency;
  robot_shoot.speed = raw_robot_shoot->initial_speed;
  ros_robot_shoot_pub_->publish(robot_shoot);
}

void RefereeSystem::RobotSentryCallback(const std::shared_ptr<roborts_sdk::sentry_info> data){
  roborts_msgs::msg::RobotSentryStatus msg;

  const uint32_t info = data->sentry_info;
  const uint16_t info_2 = data->sentry_info_2;
  const uint64_t info_3 = data->sentry_info_3;

  msg.allowed_fire_count = info & 0x7FFu;
  msg.remote_fire_exchange_count = (info >> 11) & 0xFu;
  msg.remote_health_exchange_count = (info >> 15) & 0xFu;
  msg.can_confirm_free_revive = ((info >> 19) & 0x1u) != 0;
  msg.can_exchange_immediate_revive = ((info >> 20) & 0x1u) != 0;
  msg.immediate_revive_cost = (info >> 21) & 0x3FFu;
  msg.reserved = ((info >> 31) & 0x1u) != 0;

  msg.is_out_of_combat = (info_2 & 0x1u) != 0;
  msg.team_17mm_fire_remaining = (info_2 >> 1) & 0x7FFu;
  msg.posture = (info_2 >> 12) & 0x3u;
  msg.rune_can_activate = ((info_2 >> 14) & 0x1u) != 0;
  msg.posture_enhanced = ((info_2 >> 15) & 0x1u) != 0;

  msg.attack_posture_remain_time = info_3 & 0xFFu;
  msg.defense_posture_remain_time = (info_3 >> 8) & 0xFFu;
  msg.move_posture_remain_time = (info_3 >> 16) & 0xFFu;
  msg.enhanced_attack_remain_time = (info_3 >> 32) & 0xFFu;
  msg.enhanced_defense_remain_time = (info_3 >> 40) & 0xFFu;
  msg.enhanced_move_remain_time = (info_3 >> 48) & 0xFFu;

  ros_robot_sentry_pub_->publish(msg);
}
}
