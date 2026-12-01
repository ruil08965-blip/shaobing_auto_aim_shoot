// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:srv/FricWhl.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__STRUCT_H_
#define ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Struct defined in srv/FricWhl in the package roborts_msgs.
typedef struct roborts_msgs__srv__FricWhl_Request
{
  bool open;
} roborts_msgs__srv__FricWhl_Request;

// Struct for a sequence of roborts_msgs__srv__FricWhl_Request.
typedef struct roborts_msgs__srv__FricWhl_Request__Sequence
{
  roborts_msgs__srv__FricWhl_Request * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__srv__FricWhl_Request__Sequence;


// Constants defined in the message

/// Struct defined in srv/FricWhl in the package roborts_msgs.
typedef struct roborts_msgs__srv__FricWhl_Response
{
  bool received;
} roborts_msgs__srv__FricWhl_Response;

// Struct for a sequence of roborts_msgs__srv__FricWhl_Response.
typedef struct roborts_msgs__srv__FricWhl_Response__Sequence
{
  roborts_msgs__srv__FricWhl_Response * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__srv__FricWhl_Response__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__STRUCT_H_
