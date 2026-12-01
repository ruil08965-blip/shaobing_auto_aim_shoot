// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/RobotShoot.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/robot_shoot__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_RobotShoot_speed
{
public:
  explicit Init_RobotShoot_speed(::roborts_msgs::msg::RobotShoot & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::RobotShoot speed(::roborts_msgs::msg::RobotShoot::_speed_type arg)
  {
    msg_.speed = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::RobotShoot msg_;
};

class Init_RobotShoot_frequency
{
public:
  Init_RobotShoot_frequency()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_RobotShoot_speed frequency(::roborts_msgs::msg::RobotShoot::_frequency_type arg)
  {
    msg_.frequency = std::move(arg);
    return Init_RobotShoot_speed(msg_);
  }

private:
  ::roborts_msgs::msg::RobotShoot msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::RobotShoot>()
{
  return roborts_msgs::msg::builder::Init_RobotShoot_frequency();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__BUILDER_HPP_
