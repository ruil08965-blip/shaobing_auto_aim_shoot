// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/RobotDamage.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Constant 'ARMOR'.
enum
{
  roborts_msgs__msg__RobotDamage__ARMOR = 0
};

/// Constant 'OFFLINE'.
enum
{
  roborts_msgs__msg__RobotDamage__OFFLINE = 1
};

/// Constant 'EXCEED_SHOOT_SPEED'.
enum
{
  roborts_msgs__msg__RobotDamage__EXCEED_SHOOT_SPEED = 2
};

/// Constant 'EXCEED_SHOOT_HEAT'.
enum
{
  roborts_msgs__msg__RobotDamage__EXCEED_SHOOT_HEAT = 3
};

/// Constant 'EXCEED_CHASSIS_POWER'.
enum
{
  roborts_msgs__msg__RobotDamage__EXCEED_CHASSIS_POWER = 4
};

/// Constant 'OBSTACLE_COLLISION'.
enum
{
  roborts_msgs__msg__RobotDamage__OBSTACLE_COLLISION = 5
};

/// Constant 'FORWARD'.
enum
{
  roborts_msgs__msg__RobotDamage__FORWARD = 0
};

/// Constant 'LEFT'.
enum
{
  roborts_msgs__msg__RobotDamage__LEFT = 1
};

/// Constant 'BACKWARD'.
enum
{
  roborts_msgs__msg__RobotDamage__BACKWARD = 2
};

/// Constant 'RIGHT'.
enum
{
  roborts_msgs__msg__RobotDamage__RIGHT = 3
};

/// Struct defined in msg/RobotDamage in the package roborts_msgs.
/**
  * robot damage
 */
typedef struct roborts_msgs__msg__RobotDamage
{
  uint8_t damage_type;
  uint8_t damage_source;
} roborts_msgs__msg__RobotDamage;

// Struct for a sequence of roborts_msgs__msg__RobotDamage.
typedef struct roborts_msgs__msg__RobotDamage__Sequence
{
  roborts_msgs__msg__RobotDamage * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__RobotDamage__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__STRUCT_H_
