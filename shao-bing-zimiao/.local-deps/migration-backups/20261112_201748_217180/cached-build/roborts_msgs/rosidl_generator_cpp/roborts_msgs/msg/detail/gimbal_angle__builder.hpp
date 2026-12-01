// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GimbalAngle.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/gimbal_angle__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GimbalAngle_pitch_angle
{
public:
  explicit Init_GimbalAngle_pitch_angle(::roborts_msgs::msg::GimbalAngle & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::GimbalAngle pitch_angle(::roborts_msgs::msg::GimbalAngle::_pitch_angle_type arg)
  {
    msg_.pitch_angle = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GimbalAngle msg_;
};

class Init_GimbalAngle_yaw_angle
{
public:
  explicit Init_GimbalAngle_yaw_angle(::roborts_msgs::msg::GimbalAngle & msg)
  : msg_(msg)
  {}
  Init_GimbalAngle_pitch_angle yaw_angle(::roborts_msgs::msg::GimbalAngle::_yaw_angle_type arg)
  {
    msg_.yaw_angle = std::move(arg);
    return Init_GimbalAngle_pitch_angle(msg_);
  }

private:
  ::roborts_msgs::msg::GimbalAngle msg_;
};

class Init_GimbalAngle_pitch_mode
{
public:
  explicit Init_GimbalAngle_pitch_mode(::roborts_msgs::msg::GimbalAngle & msg)
  : msg_(msg)
  {}
  Init_GimbalAngle_yaw_angle pitch_mode(::roborts_msgs::msg::GimbalAngle::_pitch_mode_type arg)
  {
    msg_.pitch_mode = std::move(arg);
    return Init_GimbalAngle_yaw_angle(msg_);
  }

private:
  ::roborts_msgs::msg::GimbalAngle msg_;
};

class Init_GimbalAngle_yaw_mode
{
public:
  Init_GimbalAngle_yaw_mode()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_GimbalAngle_pitch_mode yaw_mode(::roborts_msgs::msg::GimbalAngle::_yaw_mode_type arg)
  {
    msg_.yaw_mode = std::move(arg);
    return Init_GimbalAngle_pitch_mode(msg_);
  }

private:
  ::roborts_msgs::msg::GimbalAngle msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GimbalAngle>()
{
  return roborts_msgs::msg::builder::Init_GimbalAngle_yaw_mode();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__BUILDER_HPP_
