// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/RobotDamage.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/robot_damage__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_RobotDamage_damage_source
{
public:
  explicit Init_RobotDamage_damage_source(::roborts_msgs::msg::RobotDamage & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::RobotDamage damage_source(::roborts_msgs::msg::RobotDamage::_damage_source_type arg)
  {
    msg_.damage_source = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::RobotDamage msg_;
};

class Init_RobotDamage_damage_type
{
public:
  Init_RobotDamage_damage_type()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_RobotDamage_damage_source damage_type(::roborts_msgs::msg::RobotDamage::_damage_type_type arg)
  {
    msg_.damage_type = std::move(arg);
    return Init_RobotDamage_damage_source(msg_);
  }

private:
  ::roborts_msgs::msg::RobotDamage msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::RobotDamage>()
{
  return roborts_msgs::msg::builder::Init_RobotDamage_damage_type();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__BUILDER_HPP_
