// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/RobotStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_STATUS__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_STATUS__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/robot_status__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_RobotStatus_power_management_shooter_output
{
public:
  explicit Init_RobotStatus_power_management_shooter_output(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::RobotStatus power_management_shooter_output(::roborts_msgs::msg::RobotStatus::_power_management_shooter_output_type arg)
  {
    msg_.power_management_shooter_output = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_power_management_chassis_output
{
public:
  explicit Init_RobotStatus_power_management_chassis_output(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_power_management_shooter_output power_management_chassis_output(::roborts_msgs::msg::RobotStatus::_power_management_chassis_output_type arg)
  {
    msg_.power_management_chassis_output = std::move(arg);
    return Init_RobotStatus_power_management_shooter_output(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_power_management_gimbal_output
{
public:
  explicit Init_RobotStatus_power_management_gimbal_output(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_power_management_chassis_output power_management_gimbal_output(::roborts_msgs::msg::RobotStatus::_power_management_gimbal_output_type arg)
  {
    msg_.power_management_gimbal_output = std::move(arg);
    return Init_RobotStatus_power_management_chassis_output(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_chassis_power_limit
{
public:
  explicit Init_RobotStatus_chassis_power_limit(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_power_management_gimbal_output chassis_power_limit(::roborts_msgs::msg::RobotStatus::_chassis_power_limit_type arg)
  {
    msg_.chassis_power_limit = std::move(arg);
    return Init_RobotStatus_power_management_gimbal_output(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_shooter_barrel_heat_limit
{
public:
  explicit Init_RobotStatus_shooter_barrel_heat_limit(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_chassis_power_limit shooter_barrel_heat_limit(::roborts_msgs::msg::RobotStatus::_shooter_barrel_heat_limit_type arg)
  {
    msg_.shooter_barrel_heat_limit = std::move(arg);
    return Init_RobotStatus_chassis_power_limit(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_shooter_barrel_cooling_value
{
public:
  explicit Init_RobotStatus_shooter_barrel_cooling_value(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_shooter_barrel_heat_limit shooter_barrel_cooling_value(::roborts_msgs::msg::RobotStatus::_shooter_barrel_cooling_value_type arg)
  {
    msg_.shooter_barrel_cooling_value = std::move(arg);
    return Init_RobotStatus_shooter_barrel_heat_limit(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_maximum_hp
{
public:
  explicit Init_RobotStatus_maximum_hp(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_shooter_barrel_cooling_value maximum_hp(::roborts_msgs::msg::RobotStatus::_maximum_hp_type arg)
  {
    msg_.maximum_hp = std::move(arg);
    return Init_RobotStatus_shooter_barrel_cooling_value(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_current_hp
{
public:
  explicit Init_RobotStatus_current_hp(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_maximum_hp current_hp(::roborts_msgs::msg::RobotStatus::_current_hp_type arg)
  {
    msg_.current_hp = std::move(arg);
    return Init_RobotStatus_maximum_hp(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_robot_level
{
public:
  explicit Init_RobotStatus_robot_level(::roborts_msgs::msg::RobotStatus & msg)
  : msg_(msg)
  {}
  Init_RobotStatus_current_hp robot_level(::roborts_msgs::msg::RobotStatus::_robot_level_type arg)
  {
    msg_.robot_level = std::move(arg);
    return Init_RobotStatus_current_hp(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

class Init_RobotStatus_robot_id
{
public:
  Init_RobotStatus_robot_id()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_RobotStatus_robot_level robot_id(::roborts_msgs::msg::RobotStatus::_robot_id_type arg)
  {
    msg_.robot_id = std::move(arg);
    return Init_RobotStatus_robot_level(msg_);
  }

private:
  ::roborts_msgs::msg::RobotStatus msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::RobotStatus>()
{
  return roborts_msgs::msg::builder::Init_RobotStatus_robot_id();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_STATUS__BUILDER_HPP_
