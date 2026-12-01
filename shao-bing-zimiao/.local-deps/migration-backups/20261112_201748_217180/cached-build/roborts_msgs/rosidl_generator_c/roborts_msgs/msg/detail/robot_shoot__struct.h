// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/RobotShoot.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/RobotShoot in the package roborts_msgs.
/**
  * robot shoot data
 */
typedef struct roborts_msgs__msg__RobotShoot
{
  uint8_t frequency;
  double speed;
} roborts_msgs__msg__RobotShoot;

// Struct for a sequence of roborts_msgs__msg__RobotShoot.
typedef struct roborts_msgs__msg__RobotShoot__Sequence
{
  roborts_msgs__msg__RobotShoot * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__RobotShoot__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__STRUCT_H_
