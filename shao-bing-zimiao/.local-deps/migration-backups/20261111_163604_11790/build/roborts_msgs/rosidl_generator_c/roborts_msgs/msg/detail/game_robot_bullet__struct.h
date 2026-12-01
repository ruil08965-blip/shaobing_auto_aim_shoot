// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GameRobotBullet.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/GameRobotBullet in the package roborts_msgs.
/**
  * game robot bullet
 */
typedef struct roborts_msgs__msg__GameRobotBullet
{
  uint16_t red1;
  uint16_t red2;
  uint16_t blue1;
  uint16_t blue2;
} roborts_msgs__msg__GameRobotBullet;

// Struct for a sequence of roborts_msgs__msg__GameRobotBullet.
typedef struct roborts_msgs__msg__GameRobotBullet__Sequence
{
  roborts_msgs__msg__GameRobotBullet * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GameRobotBullet__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__STRUCT_H_
