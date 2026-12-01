// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/LurkStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__LURK_STATUS__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__LURK_STATUS__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/lurk_status__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_LurkStatus_lurk_mode
{
public:
  Init_LurkStatus_lurk_mode()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::roborts_msgs::msg::LurkStatus lurk_mode(::roborts_msgs::msg::LurkStatus::_lurk_mode_type arg)
  {
    msg_.lurk_mode = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::LurkStatus msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::LurkStatus>()
{
  return roborts_msgs::msg::builder::Init_LurkStatus_lurk_mode();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__LURK_STATUS__BUILDER_HPP_
