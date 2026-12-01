// NOLINT: This file starts with a BOM since it contain non-ASCII characters
// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/RobotHeat.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/RobotHeat in the package roborts_msgs.
/**
  * 2026 RoboMaster裁判系统协议
 */
typedef struct roborts_msgs__msg__RobotHeat
{
  uint16_t buffer_energy;
  /// 17mm发射机构的射击热量
  uint16_t shooter_17mm_barrel_heat;
  /// 42mm发射机构的射击热量
  uint16_t shooter_42mm_barrel_heat;
} roborts_msgs__msg__RobotHeat;

// Struct for a sequence of roborts_msgs__msg__RobotHeat.
typedef struct roborts_msgs__msg__RobotHeat__Sequence
{
  roborts_msgs__msg__RobotHeat * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__RobotHeat__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__STRUCT_H_
