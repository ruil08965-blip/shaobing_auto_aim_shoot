// generated from rosidl_typesupport_introspection_c/resource/idl__type_support.c.em
// with input from roborts_msgs:msg/GameRobotBullet.idl
// generated code does not contain a copyright notice

#include <stddef.h>
#include "roborts_msgs/msg/detail/game_robot_bullet__rosidl_typesupport_introspection_c.h"
#include "roborts_msgs/msg/rosidl_typesupport_introspection_c__visibility_control.h"
#include "rosidl_typesupport_introspection_c/field_types.h"
#include "rosidl_typesupport_introspection_c/identifier.h"
#include "rosidl_typesupport_introspection_c/message_introspection.h"
#include "roborts_msgs/msg/detail/game_robot_bullet__functions.h"
#include "roborts_msgs/msg/detail/game_robot_bullet__struct.h"


#ifdef __cplusplus
extern "C"
{
#endif

void roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_init_function(
  void * message_memory, enum rosidl_runtime_c__message_initialization _init)
{
  // TODO(karsten1987): initializers are not yet implemented for typesupport c
  // see https://github.com/ros2/ros2/issues/397
  (void) _init;
  roborts_msgs__msg__GameRobotBullet__init(message_memory);
}

void roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_fini_function(void * message_memory)
{
  roborts_msgs__msg__GameRobotBullet__fini(message_memory);
}

static rosidl_typesupport_introspection_c__MessageMember roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_member_array[4] = {
  {
    "red1",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__GameRobotBullet, red1),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "red2",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__GameRobotBullet, red2),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "blue1",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__GameRobotBullet, blue1),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "blue2",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__GameRobotBullet, blue2),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  }
};

static const rosidl_typesupport_introspection_c__MessageMembers roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_members = {
  "roborts_msgs__msg",  // message namespace
  "GameRobotBullet",  // message name
  4,  // number of fields
  sizeof(roborts_msgs__msg__GameRobotBullet),
  roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_member_array,  // message members
  roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_init_function,  // function to initialize message memory (memory has to be allocated)
  roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_fini_function  // function to terminate message instance (will not free memory)
};

// this is not const since it must be initialized on first access
// since C does not allow non-integral compile-time constants
static rosidl_message_type_support_t roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_type_support_handle = {
  0,
  &roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_members,
  get_message_typesupport_handle_function,
};

ROSIDL_TYPESUPPORT_INTROSPECTION_C_EXPORT_roborts_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, roborts_msgs, msg, GameRobotBullet)() {
  if (!roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_type_support_handle.typesupport_identifier) {
    roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_type_support_handle.typesupport_identifier =
      rosidl_typesupport_introspection_c__identifier;
  }
  return &roborts_msgs__msg__GameRobotBullet__rosidl_typesupport_introspection_c__GameRobotBullet_message_type_support_handle;
}
#ifdef __cplusplus
}
#endif
