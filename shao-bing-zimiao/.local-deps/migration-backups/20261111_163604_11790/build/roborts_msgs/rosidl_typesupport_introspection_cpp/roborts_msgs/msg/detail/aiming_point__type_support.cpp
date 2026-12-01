// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from roborts_msgs:msg/AimingPoint.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "roborts_msgs/msg/detail/aiming_point__struct.hpp"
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

void AimingPoint_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) roborts_msgs::msg::AimingPoint(_init);
}

void AimingPoint_fini_function(void * message_memory)
{
  auto typed_message = static_cast<roborts_msgs::msg::AimingPoint *>(message_memory);
  typed_message->~AimingPoint();
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember AimingPoint_message_member_array[3] = {
  {
    "aim_x",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_DOUBLE,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::AimingPoint, aim_x),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "aim_y",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_DOUBLE,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::AimingPoint, aim_y),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "aim_z",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_DOUBLE,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::AimingPoint, aim_z),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers AimingPoint_message_members = {
  "roborts_msgs::msg",  // message namespace
  "AimingPoint",  // message name
  3,  // number of fields
  sizeof(roborts_msgs::msg::AimingPoint),
  AimingPoint_message_member_array,  // message members
  AimingPoint_init_function,  // function to initialize message memory (memory has to be allocated)
  AimingPoint_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t AimingPoint_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &AimingPoint_message_members,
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
get_message_type_support_handle<roborts_msgs::msg::AimingPoint>()
{
  return &::roborts_msgs::msg::rosidl_typesupport_introspection_cpp::AimingPoint_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, roborts_msgs, msg, AimingPoint)() {
  return &::roborts_msgs::msg::rosidl_typesupport_introspection_cpp::AimingPoint_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif
