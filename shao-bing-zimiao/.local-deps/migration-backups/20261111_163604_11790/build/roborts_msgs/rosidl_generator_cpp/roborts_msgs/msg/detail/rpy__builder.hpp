// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/Rpy.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__RPY__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__RPY__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/rpy__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_Rpy_yaw
{
public:
  explicit Init_Rpy_yaw(::roborts_msgs::msg::Rpy & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::Rpy yaw(::roborts_msgs::msg::Rpy::_yaw_type arg)
  {
    msg_.yaw = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::Rpy msg_;
};

class Init_Rpy_pitch
{
public:
  explicit Init_Rpy_pitch(::roborts_msgs::msg::Rpy & msg)
  : msg_(msg)
  {}
  Init_Rpy_yaw pitch(::roborts_msgs::msg::Rpy::_pitch_type arg)
  {
    msg_.pitch = std::move(arg);
    return Init_Rpy_yaw(msg_);
  }

private:
  ::roborts_msgs::msg::Rpy msg_;
};

class Init_Rpy_roll
{
public:
  Init_Rpy_roll()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_Rpy_pitch roll(::roborts_msgs::msg::Rpy::_roll_type arg)
  {
    msg_.roll = std::move(arg);
    return Init_Rpy_pitch(msg_);
  }

private:
  ::roborts_msgs::msg::Rpy msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::Rpy>()
{
  return roborts_msgs::msg::builder::Init_Rpy_roll();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__RPY__BUILDER_HPP_
