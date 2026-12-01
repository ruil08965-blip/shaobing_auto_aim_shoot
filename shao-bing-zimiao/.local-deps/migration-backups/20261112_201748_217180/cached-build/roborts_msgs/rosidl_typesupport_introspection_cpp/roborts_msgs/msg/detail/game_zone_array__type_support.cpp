// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "roborts_msgs/msg/detail/game_zone_array__struct.hpp"
#include "rosidl_typesupport_introspection_cpp/field_types.hpp"
#include "rosidl_typesupport_introspection_cpp/identifier.hpp"
#include "rosidl_typesupport_introspection_cpp/message_introspection.hpp"
#include "rosidl_typesupport_introspection_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_introspection_cpp/visibility_control.h"

namespace roborts_msgs
{

namespace msg
{

namespace rosidl_typesupport_introspection_cpp
{

void GameZoneArray_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) roborts_msgs::msg::GameZoneArray(_init);
}

void GameZoneArray_fini_function(void * message_memory)
{
  auto typed_message = static_cast<roborts_msgs::msg::GameZoneArray *>(message_memory);
  typed_message->~GameZoneArray();
}

size_t size_function__GameZoneArray__zone(const void * untyped_member)
{
  (void)untyped_member;
  return 6;
}

const void * get_const_function__GameZoneArray__zone(const void * untyped_member, size_t index)
{
  const auto & member =
    *reinterpret_cast<const std::array<roborts_msgs::msg::GameZone, 6> *>(untyped_member);
  return &member[index];
}

void * get_function__GameZoneArray__zone(void * untyped_member, size_t index)
{
  auto & member =
    *reinterpret_cast<std::array<roborts_msgs::msg::GameZone, 6> *>(untyped_member);
  return &member[index];
}

void fetch_function__GameZoneArray__zone(
  const void * untyped_member, size_t index, void * untyped_value)
{
  const auto & item = *reinterpret_cast<const roborts_msgs::msg::GameZone *>(
    get_const_function__GameZoneArray__zone(untyped_member, index));
  auto & value = *reinterpret_cast<roborts_msgs::msg::GameZone *>(untyped_value);
  value = item;
}

void assign_function__GameZoneArray__zone(
  void * untyped_member, size_t index, const void * untyped_value)
{
  auto & item = *reinterpret_cast<roborts_msgs::msg::GameZone *>(
    get_function__GameZoneArray__zone(untyped_member, index));
  const auto & value = *reinterpret_cast<const roborts_msgs::msg::GameZone *>(untyped_value);
  item = value;
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember GameZoneArray_message_member_array[1] = {
  {
    "zone",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_MESSAGE,  // type
    0,  // upper bound of string
    ::rosidl_typesupport_introspection_cpp::get_message_type_support_handle<roborts_msgs::msg::GameZone>(),  // members of sub message
    true,  // is array
    6,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::GameZoneArray, zone),  // bytes offset in struct
    nullptr,  // default value
    size_function__GameZoneArray__zone,  // size() function pointer
    get_const_function__GameZoneArray__zone,  // get_const(index) function pointer
    get_function__GameZoneArray__zone,  // get(index) function pointer
    fetch_function__GameZoneArray__zone,  // fetch(index, &value) function pointer
    assign_function__GameZoneArray__zone,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers GameZoneArray_message_members = {
  "roborts_msgs::msg",  // message namespace
  "GameZoneArray",  // message name
  1,  // number of fields
  sizeof(roborts_msgs::msg::GameZoneArray),
  GameZoneArray_message_member_array,  // message members
  GameZoneArray_init_function,  // function to initialize message memory (memory has to be allocated)
  GameZoneArray_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t GameZoneArray_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &GameZoneArray_message_members,
  get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_introspection_cpp

}  // namespace msg

}  // namespace roborts_msgs


namespace rosidl_typesupport_introspection_cpp
{

template<>
ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<roborts_msgs::msg::GameZoneArray>()
{
  return &::roborts_msgs::msg::rosidl_typesupport_introspection_cpp::GameZoneArray_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, roborts_msgs, msg, GameZoneArray)() {
  return &::roborts_msgs::msg::rosidl_typesupport_introspection_cpp::GameZoneArray_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif
