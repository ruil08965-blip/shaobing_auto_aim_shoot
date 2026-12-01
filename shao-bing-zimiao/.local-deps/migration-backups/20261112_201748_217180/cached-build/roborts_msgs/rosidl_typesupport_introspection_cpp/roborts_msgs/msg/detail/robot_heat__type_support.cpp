// generated from rosidl_typesupport_introspection_cpp/resource/idl__type_support.cpp.em
// with input from roborts_msgs:msg/RobotHeat.idl
// generated code does not contain a copyright notice

#include "array"
#include "cstddef"
#include "string"
#include "vector"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_interface/macros.h"
#include "roborts_msgs/msg/detail/robot_heat__struct.hpp"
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

void RobotHeat_init_function(
  void * message_memory, rosidl_runtime_cpp::MessageInitialization _init)
{
  new (message_memory) roborts_msgs::msg::RobotHeat(_init);
}

void RobotHeat_fini_function(void * message_memory)
{
  auto typed_message = static_cast<roborts_msgs::msg::RobotHeat *>(message_memory);
  typed_message->~RobotHeat();
}

static const ::rosidl_typesupport_introspection_cpp::MessageMember RobotHeat_message_member_array[3] = {
  {
    "buffer_energy",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::RobotHeat, buffer_energy),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "shooter_17mm_barrel_heat",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::RobotHeat, shooter_17mm_barrel_heat),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  },
  {
    "shooter_42mm_barrel_heat",  // name
    ::rosidl_typesupport_introspection_cpp::ROS_TYPE_UINT16,  // type
    0,  // upper bound of string
    nullptr,  // members of sub message
    false,  // is array
    0,  // array size
    false,  // is upper bound
    offsetof(roborts_msgs::msg::RobotHeat, shooter_42mm_barrel_heat),  // bytes offset in struct
    nullptr,  // default value
    nullptr,  // size() function pointer
    nullptr,  // get_const(index) function pointer
    nullptr,  // get(index) function pointer
    nullptr,  // fetch(index, &value) function pointer
    nullptr,  // assign(index, value) function pointer
    nullptr  // resize(index) function pointer
  }
};

static const ::rosidl_typesupport_introspection_cpp::MessageMembers RobotHeat_message_members = {
  "roborts_msgs::msg",  // message namespace
  "RobotHeat",  // message name
  3,  // number of fields
  sizeof(roborts_msgs::msg::RobotHeat),
  RobotHeat_message_member_array,  // message members
  RobotHeat_init_function,  // function to initialize message memory (memory has to be allocated)
  RobotHeat_fini_function  // function to terminate message instance (will not free memory)
};

static const rosidl_message_type_support_t RobotHeat_message_type_support_handle = {
  ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  &RobotHeat_message_members,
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
get_message_type_support_handle<roborts_msgs::msg::RobotHeat>()
{
  return &::roborts_msgs::msg::rosidl_typesupport_introspection_cpp::RobotHeat_message_type_support_handle;
}

}  // namespace rosidl_typesupport_introspection_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_INTROSPECTION_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, roborts_msgs, msg, RobotHeat)() {
  return &::roborts_msgs::msg::rosidl_typesupport_introspection_cpp::RobotHeat_message_type_support_handle;
}

#ifdef __cplusplus
}
#endif
