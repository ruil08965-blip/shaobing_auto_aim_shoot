// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GameRobotHP.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/GameRobotHP in the package roborts_msgs.
typedef struct roborts_msgs__msg__GameRobotHP
{
  uint16_t ally_1_robot_hp;
  uint16_t ally_2_robot_hp;
  uint16_t ally_3_robot_hp;
  uint16_t ally_4_robot_hp;
  uint16_t reserved;
  uint16_t ally_7_robot_hp;
  uint16_t ally_outpost_hp;
  uint16_t ally_base_hp;
} roborts_msgs__msg__GameRobotHP;

// Struct for a sequence of roborts_msgs__msg__GameRobotHP.
typedef struct roborts_msgs__msg__GameRobotHP__Sequence
{
  roborts_msgs__msg__GameRobotHP * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GameRobotHP__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__STRUCT_H_
