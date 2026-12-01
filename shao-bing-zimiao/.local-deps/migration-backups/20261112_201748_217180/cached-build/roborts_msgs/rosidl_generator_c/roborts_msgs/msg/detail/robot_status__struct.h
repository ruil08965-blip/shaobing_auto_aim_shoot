// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/RobotStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_STATUS__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_STATUS__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/RobotStatus in the package roborts_msgs.
typedef struct roborts_msgs__msg__RobotStatus
{
  uint8_t robot_id;
  uint8_t robot_level;
  uint16_t current_hp;
  uint16_t maximum_hp;
  uint16_t shooter_barrel_cooling_value;
  uint16_t shooter_barrel_heat_limit;
  uint16_t chassis_power_limit;
  bool power_management_gimbal_output;
  bool power_management_chassis_output;
  bool power_management_shooter_output;
} roborts_msgs__msg__RobotStatus;

// Struct for a sequence of roborts_msgs__msg__RobotStatus.
typedef struct roborts_msgs__msg__RobotStatus__Sequence
{
  roborts_msgs__msg__RobotStatus * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__RobotStatus__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_STATUS__STRUCT_H_
