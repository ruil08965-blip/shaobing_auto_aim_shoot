// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

// Include directives for member types
// Member 'zone'
#include "roborts_msgs/msg/detail/game_zone__struct.h"

/// Struct defined in msg/GameZoneArray in the package roborts_msgs.
/**
  * game zone array
 */
typedef struct roborts_msgs__msg__GameZoneArray
{
  roborts_msgs__msg__GameZone zone[6];
} roborts_msgs__msg__GameZoneArray;

// Struct for a sequence of roborts_msgs__msg__GameZoneArray.
typedef struct roborts_msgs__msg__GameZoneArray__Sequence
{
  roborts_msgs__msg__GameZoneArray * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GameZoneArray__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__STRUCT_H_
