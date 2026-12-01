// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GameZone.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/game_zone__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GameZone_active
{
public:
  explicit Init_GameZone_active(::roborts_msgs::msg::GameZone & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::GameZone active(::roborts_msgs::msg::GameZone::_active_type arg)
  {
    msg_.active = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GameZone msg_;
};

class Init_GameZone_type
{
public:
  Init_GameZone_type()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_GameZone_active type(::roborts_msgs::msg::GameZone::_type_type arg)
  {
    msg_.type = std::move(arg);
    return Init_GameZone_active(msg_);
  }

private:
  ::roborts_msgs::msg::GameZone msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GameZone>()
{
  return roborts_msgs::msg::builder::Init_GameZone_type();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__BUILDER_HPP_
