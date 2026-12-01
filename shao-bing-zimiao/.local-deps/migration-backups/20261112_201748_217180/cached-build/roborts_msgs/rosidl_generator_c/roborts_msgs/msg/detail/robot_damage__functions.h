// generated from rosidl_generator_c/resource/idl__functions.h.em
// with input from roborts_msgs:msg/RobotDamage.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__FUNCTIONS_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__FUNCTIONS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stdlib.h>

#include "rosidl_runtime_c/visibility_control.h"
#include "roborts_msgs/msg/rosidl_generator_c__visibility_control.h"

#include "roborts_msgs/msg/detail/robot_damage__struct.h"

/// Initialize msg/RobotDamage message.
/**
 * If the init function is called twice for the same message without
 * calling fini inbetween previously allocated memory will be leaked.
 * \param[in,out] msg The previously allocated message pointer.
 * Fields without a default value will not be initialized by this function.
 * You might want to call memset(msg, 0, sizeof(
 * roborts_msgs__msg__RobotDamage
 * )) before or use
 * roborts_msgs__msg__RobotDamage__create()
 * to allocate and initialize the message.
 * \return true if initialization was successful, otherwise false
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotDamage__init(roborts_msgs__msg__RobotDamage * msg);

/// Finalize msg/RobotDamage message.
/**
 * \param[in,out] msg The allocated message pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotDamage__fini(roborts_msgs__msg__RobotDamage * msg);

/// Create msg/RobotDamage message.
/**
 * It allocates the memory for the message, sets the memory to zero, and
 * calls
 * roborts_msgs__msg__RobotDamage__init().
 * \return The pointer to the initialized message if successful,
 * otherwise NULL
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
roborts_msgs__msg__RobotDamage *
roborts_msgs__msg__RobotDamage__create();

/// Destroy msg/RobotDamage message.
/**
 * It calls
 * roborts_msgs__msg__RobotDamage__fini()
 * and frees the memory of the message.
 * \param[in,out] msg The allocated message pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotDamage__destroy(roborts_msgs__msg__RobotDamage * msg);

/// Check for msg/RobotDamage message equality.
/**
 * \param[in] lhs The message on the left hand size of the equality operator.
 * \param[in] rhs The message on the right hand size of the equality operator.
 * \return true if messages are equal, otherwise false.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotDamage__are_equal(const roborts_msgs__msg__RobotDamage * lhs, const roborts_msgs__msg__RobotDamage * rhs);

/// Copy a msg/RobotDamage message.
/**
 * This functions performs a deep copy, as opposed to the shallow copy that
 * plain assignment yields.
 *
 * \param[in] input The source message pointer.
 * \param[out] output The target message pointer, which must
 *   have been initialized before calling this function.
 * \return true if successful, or false if either pointer is null
 *   or memory allocation fails.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotDamage__copy(
  const roborts_msgs__msg__RobotDamage * input,
  roborts_msgs__msg__RobotDamage * output);

/// Initialize array of msg/RobotDamage messages.
/**
 * It allocates the memory for the number of elements and calls
 * roborts_msgs__msg__RobotDamage__init()
 * for each element of the array.
 * \param[in,out] array The allocated array pointer.
 * \param[in] size The size / capacity of the array.
 * \return true if initialization was successful, otherwise false
 * If the array pointer is valid and the size is zero it is guaranteed
 # to return true.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotDamage__Sequence__init(roborts_msgs__msg__RobotDamage__Sequence * array, size_t size);

/// Finalize array of msg/RobotDamage messages.
/**
 * It calls
 * roborts_msgs__msg__RobotDamage__fini()
 * for each element of the array and frees the memory for the number of
 * elements.
 * \param[in,out] array The initialized array pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotDamage__Sequence__fini(roborts_msgs__msg__RobotDamage__Sequence * array);

/// Create array of msg/RobotDamage messages.
/**
 * It allocates the memory for the array and calls
 * roborts_msgs__msg__RobotDamage__Sequence__init().
 * \param[in] size The size / capacity of the array.
 * \return The pointer to the initialized array if successful, otherwise NULL
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
roborts_msgs__msg__RobotDamage__Sequence *
roborts_msgs__msg__RobotDamage__Sequence__create(size_t size);

/// Destroy array of msg/RobotDamage messages.
/**
 * It calls
 * roborts_msgs__msg__RobotDamage__Sequence__fini()
 * on the array,
 * and frees the memory of the array.
 * \param[in,out] array The initialized array pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotDamage__Sequence__destroy(roborts_msgs__msg__RobotDamage__Sequence * array);

/// Check for msg/RobotDamage message array equality.
/**
 * \param[in] lhs The message array on the left hand size of the equality operator.
 * \param[in] rhs The message array on the right hand size of the equality operator.
 * \return true if message arrays are equal in size and content, otherwise false.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotDamage__Sequence__are_equal(const roborts_msgs__msg__RobotDamage__Sequence * lhs, const roborts_msgs__msg__RobotDamage__Sequence * rhs);

/// Copy an array of msg/RobotDamage messages.
/**
 * This functions performs a deep copy, as opposed to the shallow copy that
 * plain assignment yields.
 *
 * \param[in] input The source array pointer.
 * \param[out] output The target array pointer, which must
 *   have been initialized before calling this function.
 * \return true if successful, or false if either pointer
 *   is null or memory allocation fails.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotDamage__Sequence__copy(
  const roborts_msgs__msg__RobotDamage__Sequence * input,
  roborts_msgs__msg__RobotDamage__Sequence * output);

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__FUNCTIONS_H_
