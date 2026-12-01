// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/AimingPoint.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/AimingPoint in the package roborts_msgs.
typedef struct roborts_msgs__msg__AimingPoint
{
  double aim_x;
  double aim_y;
  double aim_z;
} roborts_msgs__msg__AimingPoint;

// Struct for a sequence of roborts_msgs__msg__AimingPoint.
typedef struct roborts_msgs__msg__AimingPoint__Sequence
{
  roborts_msgs__msg__AimingPoint * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__AimingPoint__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__STRUCT_H_
