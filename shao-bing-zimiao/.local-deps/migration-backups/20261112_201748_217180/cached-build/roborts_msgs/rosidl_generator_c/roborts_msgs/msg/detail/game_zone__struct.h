// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GameZone.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Constant 'RED_HP_RECOVERY'.
enum
{
  roborts_msgs__msg__GameZone__RED_HP_RECOVERY = 1
};

/// Constant 'RED_BULLET_SUPPLY'.
enum
{
  roborts_msgs__msg__GameZone__RED_BULLET_SUPPLY = 2
};

/// Constant 'BLUE_HP_RECOVERY'.
enum
{
  roborts_msgs__msg__GameZone__BLUE_HP_RECOVERY = 3
};

/// Constant 'BLUE_BULLET_SUPPLY'.
enum
{
  roborts_msgs__msg__GameZone__BLUE_BULLET_SUPPLY = 4
};

/// Constant 'DISABLE_SHOOTING'.
enum
{
  roborts_msgs__msg__GameZone__DISABLE_SHOOTING = 5
};

/// Constant 'DISABLE_MOVEMENT'.
enum
{
  roborts_msgs__msg__GameZone__DISABLE_MOVEMENT = 6
};

/// Struct defined in msg/GameZone in the package roborts_msgs.
/**
  * game zone
 */
typedef struct roborts_msgs__msg__GameZone
{
  uint8_t type;
  bool active;
} roborts_msgs__msg__GameZone;

// Struct for a sequence of roborts_msgs__msg__GameZone.
typedef struct roborts_msgs__msg__GameZone__Sequence
{
  roborts_msgs__msg__GameZone * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GameZone__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__STRUCT_H_
