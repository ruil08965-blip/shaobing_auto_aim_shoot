// generated from rosidl_generator_c/resource/idl__struct.h.em
// with input from roborts_msgs:srv/ShootCmd.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__STRUCT_H_
#define ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__STRUCT_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>


// Constants defined in the message

/// Constant 'STOP'.
enum
{
  roborts_msgs__srv__ShootCmd_Request__STOP = 0
};

/// Constant 'ONCE'.
enum
{
  roborts_msgs__srv__ShootCmd_Request__ONCE = 1
};

/// Constant 'CONTINUOUS'.
enum
{
  roborts_msgs__srv__ShootCmd_Request__CONTINUOUS = 2
};

/// Struct defined in srv/ShootCmd in the package roborts_msgs.
typedef struct roborts_msgs__srv__ShootCmd_Request
{
  uint8_t mode;
  uint8_t number;
} roborts_msgs__srv__ShootCmd_Request;

// Struct for a sequence of roborts_msgs__srv__ShootCmd_Request.
typedef struct roborts_msgs__srv__ShootCmd_Request__Sequence
{
  roborts_msgs__srv__ShootCmd_Request * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__srv__ShootCmd_Request__Sequence;


// Constants defined in the message

/// Struct defined in srv/ShootCmd in the package roborts_msgs.
typedef struct roborts_msgs__srv__ShootCmd_Response
{
  bool received;
} roborts_msgs__srv__ShootCmd_Response;

// Struct for a sequence of roborts_msgs__srv__ShootCmd_Response.
typedef struct roborts_msgs__srv__ShootCmd_Response__Sequence
{
  roborts_msgs__srv__ShootCmd_Response * data;
  /// The number of valid items in data
  size_t size;
  /// The number of allocated items in data
  size_t capacity;
} roborts_msgs__srv__ShootCmd_Response__Sequence;

#ifdef __cplusplus
}
#endif

#endif  // ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__STRUCT_H_
