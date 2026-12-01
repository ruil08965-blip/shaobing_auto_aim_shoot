// NOLINT: This file starts with a BOM since it contain non-ASCII characters
// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from rm_decision_interfaces:msg/AllRobotHP.idl
// generated code does not contain a copyright notice

#ifndef RM_DECISION_INTERFACES__MSG__DETAIL__ALL_ROBOT_HP__STRUCT_H_
#define RM_DECISION_INTERFACES__MSG__DETAIL__ALL_ROBOT_HP__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/AllRobotHP in the package rm_decision_interfaces.
/**
  * v2026.1.2.0 0x0003 机器人血量数据
  * 严格匹配2026官方RoboMaster协议
 */
typedef struct rm_decision_interfaces__msg__AllRobotHP
{
  /// 己方1号英雄
  uint16_t ally_1_robot_hp;
  /// 己方2号工程
  uint16_t ally_2_robot_hp;
  /// 己方3号步兵
  uint16_t ally_3_robot_hp;
  /// 己方4号步兵
  uint16_t ally_4_robot_hp;
  /// 保留位
  uint16_t reserved;
  /// 己方7号哨兵
  uint16_t ally_7_robot_hp;
  /// 己方前哨站
  uint16_t ally_outpost_hp;
  /// 己方基地
  uint16_t ally_base_hp;
} rm_decision_interfaces__msg__AllRobotHP;

// Struct for a sequence of rm_decision_interfaces__msg__AllRobotHP.
typedef struct rm_decision_interfaces__msg__AllRobotHP__Sequence
{
  rm_decision_interfaces__msg__AllRobotHP * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} rm_decision_interfaces__msg__AllRobotHP__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // RM_DECISION_INTERFACES__MSG__DETAIL__ALL_ROBOT_HP__STRUCT_H_
