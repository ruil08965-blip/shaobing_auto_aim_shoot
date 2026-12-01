// generated from rosidl_generator_c/resource/idl__functions.h.em
// with input from roborts_msgs:msg/RobotHeat.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__FUNCTIONS_H_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__FUNCTIONS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stdlib.h>

#include "rosidl_runtime_c/visibility_control.h"
#include "roborts_msgs/msg/rosidl_generator_c__visibility_control.h"

#include "roborts_msgs/msg/detail/robot_heat__struct.h"

/// Initialize msg/RobotHeat message.
/**
 * If the init function is called twice for the same message without
 * calling fini inbetween previously allocated memory will be leaked.
 * \param[in,out] msg The previously allocated message pointer.
 * Fields without a default value will not be initialized by this function.
 * You might want to call memset(msg, 0, sizeof(
 * roborts_msgs__msg__RobotHeat
 * )) before or use
 * roborts_msgs__msg__RobotHeat__create()
 * to allocate and initialize the message.
 * \return true if initialization was successful, otherwise false
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotHeat__init(roborts_msgs__msg__RobotHeat * msg);

/// Finalize msg/RobotHeat message.
/**
 * \param[in,out] msg The allocated message pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotHeat__fini(roborts_msgs__msg__RobotHeat * msg);

/// Create msg/RobotHeat message.
/**
 * It allocates the memory for the message, sets the memory to zero, and
 * calls
 * roborts_msgs__msg__RobotHeat__init().
 * \return The pointer to the initialized message if successful,
 * otherwise NULL
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
roborts_msgs__msg__RobotHeat *
roborts_msgs__msg__RobotHeat__create();

/// Destroy msg/RobotHeat message.
/**
 * It calls
 * roborts_msgs__msg__RobotHeat__fini()
 * and frees the memory of the message.
 * \param[in,out] msg The allocated message pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotHeat__destroy(roborts_msgs__msg__RobotHeat * msg);

/// Check for msg/RobotHeat message equality.
/**
 * \param[in] lhs The message on the left hand size of the equality operator.
 * \param[in] rhs The message on the right hand size of the equality operator.
 * \return true if messages are equal, otherwise false.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotHeat__are_equal(const roborts_msgs__msg__RobotHeat * lhs, const roborts_msgs__msg__RobotHeat * rhs);

/// Copy a msg/RobotHeat message.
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
roborts_msgs__msg__RobotHeat__copy(
  const roborts_msgs__msg__RobotHeat * input,
  roborts_msgs__msg__RobotHeat * output);

/// Initialize array of msg/RobotHeat messages.
/**
 * It allocates the memory for the number of elements and calls
 * roborts_msgs__msg__RobotHeat__init()
 * for each element of the array.
 * \param[in,out] array The allocated array pointer.
 * \param[in] size The size / capacity of the array.
 * \return true if initialization was successful, otherwise false
 * If the array pointer is valid and the size is zero it is guaranteed
 # to return true.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotHeat__Sequence__init(roborts_msgs__msg__RobotHeat__Sequence * array, size_t size);

/// Finalize array of msg/RobotHeat messages.
/**
 * It calls
 * roborts_msgs__msg__RobotHeat__fini()
 * for each element of the array and frees the memory for the number of
 * elements.
 * \param[in,out] array The initialized array pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotHeat__Sequence__fini(roborts_msgs__msg__RobotHeat__Sequence * array);

/// Create array of msg/RobotHeat messages.
/**
 * It allocates the memory for the array and calls
 * roborts_msgs__msg__RobotHeat__Sequence__init().
 * \param[in] size The size / capacity of the array.
 * \return The pointer to the initialized array if successful, otherwise NULL
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
roborts_msgs__msg__RobotHeat__Sequence *
roborts_msgs__msg__RobotHeat__Sequence__create(size_t size);

/// Destroy array of msg/RobotHeat messages.
/**
 * It calls
 * roborts_msgs__msg__RobotHeat__Sequence__fini()
 * on the array,
 * and frees the memory of the array.
 * \param[in,out] array The initialized array pointer.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
void
roborts_msgs__msg__RobotHeat__Sequence__destroy(roborts_msgs__msg__RobotHeat__Sequence * array);

/// Check for msg/RobotHeat message array equality.
/**
 * \param[in] lhs The message array on the left hand size of the equality operator.
 * \param[in] rhs The message array on the right hand size of the equality operator.
 * \return true if message arrays are equal in size and content, otherwise false.
 */
ROSIDL_GENERATOR_C_PUBLIC_roborts_msgs
bool
roborts_msgs__msg__RobotHeat__Sequence__are_equal(const roborts_msgs__msg__RobotHeat__Sequence * lhs, const roborts_msgs__msg__RobotHeat__Sequence * rhs);

/// Copy an array of msg/RobotHeat messages.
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
roborts_msgs__msg__RobotHeat__Sequence__copy(
  const roborts_msgs__msg__RobotHeat__Sequence * input,
  roborts_msgs__msg__RobotHeat__Sequence * output);

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__FUNCTIONS_H_
