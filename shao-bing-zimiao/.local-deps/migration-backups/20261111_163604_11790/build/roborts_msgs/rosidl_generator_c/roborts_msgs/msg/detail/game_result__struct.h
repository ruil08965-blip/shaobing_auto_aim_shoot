// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:msg/GameResult.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_RESULT__STRUCT_H_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_RESULT__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Constant 'DRAW'.
enum
{
  roborts_msgs__msg__GameResult__DRAW = 0
};

/// Constant 'RED_WIN'.
enum
{
  roborts_msgs__msg__GameResult__RED_WIN = 1
};

/// Constant 'BLUE_WIN'.
enum
{
  roborts_msgs__msg__GameResult__BLUE_WIN = 2
};

/// Struct defined in msg/GameResult in the package roborts_msgs.
/**
  * game result
 */
typedef struct roborts_msgs__msg__GameResult
{
  uint8_t result;
} roborts_msgs__msg__GameResult;

// Struct for a sequence of roborts_msgs__msg__GameResult.
typedef struct roborts_msgs__msg__GameResult__Sequence
{
  roborts_msgs__msg__GameResult * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__msg__GameResult__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_RESULT__STRUCT_H_
