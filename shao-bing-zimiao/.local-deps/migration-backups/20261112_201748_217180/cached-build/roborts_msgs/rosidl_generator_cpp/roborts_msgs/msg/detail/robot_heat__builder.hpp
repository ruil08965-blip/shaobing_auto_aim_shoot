// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/RobotHeat.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/robot_heat__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_RobotHeat_shooter_42mm_barrel_heat
{
public:
  explicit Init_RobotHeat_shooter_42mm_barrel_heat(::roborts_msgs::msg::RobotHeat & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::RobotHeat shooter_42mm_barrel_heat(::roborts_msgs::msg::RobotHeat::_shooter_42mm_barrel_heat_type arg)
  {
    msg_.shooter_42mm_barrel_heat = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::RobotHeat msg_;
};

class Init_RobotHeat_shooter_17mm_barrel_heat
{
public:
  explicit Init_RobotHeat_shooter_17mm_barrel_heat(::roborts_msgs::msg::RobotHeat & msg)
  : msg_(msg)
  {}
  Init_RobotHeat_shooter_42mm_barrel_heat shooter_17mm_barrel_heat(::roborts_msgs::msg::RobotHeat::_shooter_17mm_barrel_heat_type arg)
  {
    msg_.shooter_17mm_barrel_heat = std::move(arg);
    return Init_RobotHeat_shooter_42mm_barrel_heat(msg_);
  }

private:
  ::roborts_msgs::msg::RobotHeat msg_;
};

class Init_RobotHeat_buffer_energy
{
public:
  Init_RobotHeat_buffer_energy()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_RobotHeat_shooter_17mm_barrel_heat buffer_energy(::roborts_msgs::msg::RobotHeat::_buffer_energy_type arg)
  {
    msg_.buffer_energy = std::move(arg);
    return Init_RobotHeat_shooter_17mm_barrel_heat(msg_);
  }

private:
  ::roborts_msgs::msg::RobotHeat msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::RobotHeat>()
{
  return roborts_msgs::msg::builder::Init_RobotHeat_buffer_energy();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__BUILDER_HPP_
