// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/AimingPoint.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/aiming_point__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_AimingPoint_aim_z
{
public:
  explicit Init_AimingPoint_aim_z(::roborts_msgs::msg::AimingPoint & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::AimingPoint aim_z(::roborts_msgs::msg::AimingPoint::_aim_z_type arg)
  {
    msg_.aim_z = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::AimingPoint msg_;
};

class Init_AimingPoint_aim_y
{
public:
  explicit Init_AimingPoint_aim_y(::roborts_msgs::msg::AimingPoint & msg)
  : msg_(msg)
  {}
  Init_AimingPoint_aim_z aim_y(::roborts_msgs::msg::AimingPoint::_aim_y_type arg)
  {
    msg_.aim_y = std::move(arg);
    return Init_AimingPoint_aim_z(msg_);
  }

private:
  ::roborts_msgs::msg::AimingPoint msg_;
};

class Init_AimingPoint_aim_x
{
public:
  Init_AimingPoint_aim_x()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_AimingPoint_aim_y aim_x(::roborts_msgs::msg::AimingPoint::_aim_x_type arg)
  {
    msg_.aim_x = std::move(arg);
    return Init_AimingPoint_aim_y(msg_);
  }

private:
  ::roborts_msgs::msg::AimingPoint msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::AimingPoint>()
{
  return roborts_msgs::msg::builder::Init_AimingPoint_aim_x();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__BUILDER_HPP_
