// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GimbalAngle.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in msg/GimbalAngle in the package roborts_msgs.
/**
  * gimbal feedback angle data
 */
typedef struct roborts_msgs__msg__GimbalAngle
{
  bool yaw_mode;
  bool pitch_mode;
  double yaw_angle;
  double pitch_angle;
} roborts_msgs__msg__GimbalAngle;

// Struct for a sequence of roborts_msgs__msg__GimbalAngle.
typedef struct roborts_msgs__msg__GimbalAngle__Sequence
{
  roborts_msgs__msg__GimbalAngle * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GimbalAngle__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__STRUCT_H_
