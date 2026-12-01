// generated from rosidl_typesupport_introspection_c/resource/idl__type_support.c.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice

#include <stddef.h>
#include "roborts_msgs/msg/detail/game_zone_array__rosidl_typesupport_introspection_c.h"
#include "roborts_msgs/msg/rosidl_typesupport_introspection_c__visibility_control.h"
#include "rosidl_typesupport_introspection_c/field_types.h"
#include "rosidl_typesupport_introspection_c/identifier.h"
#include "rosidl_typesupport_introspection_c/message_introspection.h"
#include "roborts_msgs/msg/detail/game_zone_array__functions.h"
#include "roborts_msgs/msg/detail/game_zone_array__struct.h"


// Include directives for member types
// Member `zone`
#include "roborts_msgs/msg/game_zone.h"
// Member `zone`
#include "roborts_msgs/msg/detail/game_zone__rosidl_typesupport_introspection_c.h"

#ifdef __cplusplus
extern "C"
{
#endif

void roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_init_function(
  void * message_memory, enum rosidl_runtime_c__message_initialization _init)
{
  // TODO(karsten1987): initializers are not yet implemented for typesupport c
  // see https://github.com/ros2/ros2/issues/397
  (void) _init;
  roborts_msgs__msg__GameZoneArray__init(message_memory);
}

void roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_fini_function(void * message_memory)
{
  roborts_msgs__msg__GameZoneArray__fini(message_memory);
}

size_t roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__size_function__GameZoneArray__zone(
  const void * untyped_member)
{
  (void)untyped_member;
  return 6;
}

const void * roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__get_const_function__GameZoneArray__zone(
  const void * untyped_member, size_t index)
{
  const roborts_msgs__msg__GameZone * member =
    (const roborts_msgs__msg__GameZone *)(untyped_member);
  return &member[index];
}

void * roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__get_function__GameZoneArray__zone(
  void * untyped_member, size_t index)
{
  roborts_msgs__msg__GameZone * member =
    (roborts_msgs__msg__GameZone *)(untyped_member);
  return &member[index];
}

void roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__fetch_function__GameZoneArray__zone(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const roborts_msgs__msg__GameZone * item =
    ((const roborts_msgs__msg__GameZone *)
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__get_const_function__GameZoneArray__zone(untyped_member, index));
  roborts_msgs__msg__GameZone * value =
    (roborts_msgs__msg__GameZone *)(untyped_value);
  *value = *item;
}

void roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__assign_function__GameZoneArray__zone(
  void * untyped_member, size_t index, const void * untyped_value)
{
  roborts_msgs__msg__GameZone * item =
    ((roborts_msgs__msg__GameZone *)
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__get_function__GameZoneArray__zone(untyped_member, index));
  const roborts_msgs__msg__GameZone * value =
    (const roborts_msgs__msg__GameZone *)(untyped_value);
  *item = *value;
}

static rosidl_typesupport_introspection_c__MessageMember roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_member_array[1] = {
  {
    "zone",  // name
    rosidl_typesupport_introspection_c__ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    NULL,  // members of sub message (initialized later)
    true,  // is array
    6,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs__msg__GameZoneArray, zone),  // bytes offset in struct
    NULL,  // default value
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__size_function__GameZoneArray__zone,  // size() function pointer
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__get_const_function__GameZoneArray__zone,  // get_const(index) function pointer
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__get_function__GameZoneArray__zone,  // get(index) function pointer
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__fetch_function__GameZoneArray__zone,  // fetch(index, &value) function pointer
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__assign_function__GameZoneArray__zone,  // assign(index, value) function pointer
    NULL  // resize(index) function pointer
  }
};

static const rosidl_typesupport_introspection_c__MessageMembers roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_members = {
  "roborts_msgs__msg",  // message namespace
  "GameZoneArray",  // message name
  1,  // number of fields
  sizeof(roborts_msgs__msg__GameZoneArray),
  roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_member_array,  // message members
  roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_init_function,  // function to initialize message memory (memory has to be allocated)
  roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_fini_function  // function to terminate message instance (will not free memory)
};

// this is not const since it must be initialized on first access
// since C does not allow non-integral compile-time constants
static rosidl_message_type_support_t roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_type_support_handle = {
  0,
  &roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_members,
  get_message_typesupport_handle_function,
};

ROSIDL_TYPESUPPORT_INTROSPECTION_C_EXPORT_roborts_msgs
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, roborts_msgs, msg, GameZoneArray)() {
  roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_member_array[0].members_ =
    ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_c, roborts_msgs, msg, GameZone)();
  if (!roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_type_support_handle.typesupport_identifier) {
    roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_type_support_handle.typesupport_identifier =
      rosidl_typesupport_introspection_c__identifier;
  }
  return &roborts_msgs__msg__GameZoneArray__rosidl_typesupport_introspection_c__GameZoneArray_message_type_support_handle;
}
#ifdef __cplusplus
}
#endif
