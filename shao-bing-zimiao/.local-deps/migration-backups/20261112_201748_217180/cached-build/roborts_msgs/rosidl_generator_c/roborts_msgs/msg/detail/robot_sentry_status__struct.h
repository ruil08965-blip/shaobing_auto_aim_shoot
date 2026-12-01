// NOLINT: This file starts with a BOM since it contain non-ASCII characters
// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/RobotSentryStatus in the package roborts_msgs.
typedef struct roborts_msgs__msg__RobotSentryStatus
{
  /// bit 0-10: 除远程兑换外，哨兵机器人成功兑换的允许发弹量
  uint32_t allowed_fire_count;
  /// bit 11-14: 哨兵机器人成功远程兑换允许发弹量的次数
  uint8_t remote_fire_exchange_count;
  /// bit 15-18: 哨兵机器人成功远程兑换血量的次数
  uint8_t remote_health_exchange_count;
  /// bit 19: 是否可以确认免费复活
  bool can_confirm_free_revive;
  /// bit 20: 是否可以兑换立即复活
  bool can_exchange_immediate_revive;
  /// bit 21-30: 兑换立即复活需要的金币数
  uint16_t immediate_revive_cost;
  /// bit 31: 保留
  uint8_t reserved;
  /// bit 0: 哨兵当前是否处于脱战状态
  bool is_out_of_combat;
  /// bit 1-11: 队伍 17mm 允许发弹量的剩余可兑换数
  uint16_t team_17mm_fire_remaining;
  /// bit 12-15: 保留
  uint8_t reserved_1;
} roborts_msgs__msg__RobotSentryStatus;

// Struct for a sequence of roborts_msgs__msg__RobotSentryStatus.
typedef struct roborts_msgs__msg__RobotSentryStatus__Sequence
{
  roborts_msgs__msg__RobotSentryStatus * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__RobotSentryStatus__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__STRUCT_H_
