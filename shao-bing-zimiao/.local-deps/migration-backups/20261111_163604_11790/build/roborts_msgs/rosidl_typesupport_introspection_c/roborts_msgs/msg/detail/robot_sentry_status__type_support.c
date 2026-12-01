// generated from rosidl_typesupport_introspection_c/resource/idl__type_support.c.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice

#include <stddef.h>
#include "roborts_msgs/msg/detail/robot_sentry_status__rosidl_typesupport_introspection_c.h"
#include "roborts_msgs/msg/rosidl_typesupport_introspection_c__visibility_control.h"
#include "rosidl_typesupport_introspection_c/field_types.h"
#include "rosidl_typesupport_introspection_c/identifier.h"
#include "rosidl_typesupport_introspection_c/message_introspection.h"
#include "roborts_msgs/msg/detail/robot_sentry_status__functions.h"
#include "roborts_msgs/msg/detail/robot_sentry_status__struct.h"


#ifdef __cplusplus
extern "C"
{
#endif

void roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_init_function(
  void * message_memory, enum rosidl_runtime_c__message_initialization _init)
{
  // TODO(karsten1987): initializers are not yet implemented for typesupport c
  // see https://github.com/ros2/ros2/issues/397
  (void) _init;
  roborts_msgs__msg__RobotSentryStatus__init(message_memory);
}

void roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_fini_function(void * message_memory)
{
  roborts_msgs__msg__RobotSentryStatus__fini(message_memory);
}

static rosidl_typesupport_introspection_c__MessageMember roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_member_array[10] = {
  {
    "allowed_fire_count",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT32,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, allowed_fire_count),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "remote_fire_exchange_count",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT8,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, remote_fire_exchange_count),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "remote_health_exchange_count",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT8,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, remote_health_exchange_count),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "can_confirm_free_revive",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_BOOLEAN,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, can_confirm_free_revive),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "can_exchange_immediate_revive",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_BOOLEAN,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, can_exchange_immediate_revive),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "immediate_revive_cost",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, immediate_revive_cost),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "reserved",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT8,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, reserved),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "is_out_of_combat",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_BOOLEAN,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, is_out_of_combat),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "team_17mm_fire_remaining",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, team_17mm_fire_remaining),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  },
  {
    "reserved_1",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_UINT8,  // type
    0,  // upper bound of string
    NULL,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__RobotSentryStatus, reserved_1),  // bytes offset in struct
    NULL,  // default value
    NULL,  // size() function pointer
    NULL,  // get_const(index) function pointer
    NULL,  // get(index) function pointer
    NULL,  // fetch(index, &value) function pointer
    NULL,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  }
};

static const rosidl_typesupport_introspection_c__MessageMembers roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_members = {
  "roborts_msgs__msg",  // message namespace
  "RobotSentryStatus",  // message name
  10,  // number of fields
  sizeof(roborts_msgs__msg__RobotSentryStatus),
  roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_member_array,  // message members
  roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_init_function,  // function to initialize message memory (memory has to be allocated)
  roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_fini_function  // function to terminate message instance (will not free memory)
};

// this is not const since it must be initialized on first access
// since C does not allow non-integral compile-time constants
static rosidl_message_type_support_t roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_type_support_handle = {
  0,
  &roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_members,
  get_message_typesupport_handle_function,
};

ROSIDL_TYPESUPPORT_INTROSPECTION_C_EXPORT_roborts_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, roborts_msgs, msg, RobotSentryStatus)() {
  if (!roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_type_support_handle.typesupport_identifier) {
    roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_type_support_handle.typesupport_identifier =
      rosidl_typesupport_introspection_c__identifier;
  }
  return &roborts_msgs__msg__RobotSentryStatus__rosidl_typesupport_introspection_c__RobotSentryStatus_message_type_support_handle;
}
#ifdef __cplusplus
}
#endif
