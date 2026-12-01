// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/LurkStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__LURK_STATUS__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__LURK_STATUS__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Constant 'LURK_STATUS_NORMAL'.
enum
{
  roborts_msgs__msg__LurkStatus__LURK_STATUS_NORMAL = 0
};

/// Constant 'LURK_STATUS_READY'.
enum
{
  roborts_msgs__msg__LurkStatus__LURK_STATUS_READY = 1
};

/// Constant 'LURK_STATUS_LURKING'.
enum
{
  roborts_msgs__msg__LurkStatus__LURK_STATUS_LURKING = 2
};

/// Struct defined in msg/LurkStatus in the package roborts_msgs.
/**
  * lurking status
 */
typedef struct roborts_msgs__msg__LurkStatus
{
  uint8_t lurk_mode;
} roborts_msgs__msg__LurkStatus;

// Struct for a sequence of roborts_msgs__msg__LurkStatus.
typedef struct roborts_msgs__msg__LurkStatus__Sequence
{
  roborts_msgs__msg__LurkStatus * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__LurkStatus__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__LURK_STATUS__STRUCT_H_
