// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GameStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Constant 'READY'.
enum
{
  roborts_msgs__msg__GameStatus__READY = 0
};

/// Constant 'PREPARATION'.
enum
{
  roborts_msgs__msg__GameStatus__PREPARATION = 1
};

/// Constant 'INITIALIZE'.
enum
{
  roborts_msgs__msg__GameStatus__INITIALIZE = 2
};

/// Constant 'FIVE_SEC_CD'.
enum
{
  roborts_msgs__msg__GameStatus__FIVE_SEC_CD = 3
};

/// Constant 'GAME'.
enum
{
  roborts_msgs__msg__GameStatus__GAME = 4
};

/// Constant 'END'.
enum
{
  roborts_msgs__msg__GameStatus__END = 5
};

/// Struct defined in msg/GameStatus in the package roborts_msgs.
/**
  * game status
 */
typedef struct roborts_msgs__msg__GameStatus
{
  uint8_t game_status;
  uint16_t remaining_time;
} roborts_msgs__msg__GameStatus;

// Struct for a sequence of roborts_msgs__msg__GameStatus.
typedef struct roborts_msgs__msg__GameStatus__Sequence
{
  roborts_msgs__msg__GameStatus * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GameStatus__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__STRUCT_H_
