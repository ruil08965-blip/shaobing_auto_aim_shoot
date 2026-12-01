// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/robot_sentry_status__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_RobotSentryStatus_reserved_1
{
public:
  explicit Init_RobotSentryStatus_reserved_1(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::RobotSentryStatus reserved_1(::roborts_msgs::msg::RobotSentryStatus::_reserved_1_type arg)
  {
    msg_.reserved_1 = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_team_17mm_fire_remaining
{
public:
  explicit Init_RobotSentryStatus_team_17mm_fire_remaining(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_reserved_1 team_17mm_fire_remaining(::roborts_msgs::msg::RobotSentryStatus::_team_17mm_fire_remaining_type arg)
  {
    msg_.team_17mm_fire_remaining = std::move(arg);
    return Init_RobotSentryStatus_reserved_1(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_is_out_of_combat
{
public:
  explicit Init_RobotSentryStatus_is_out_of_combat(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_team_17mm_fire_remaining is_out_of_combat(::roborts_msgs::msg::RobotSentryStatus::_is_out_of_combat_type arg)
  {
    msg_.is_out_of_combat = std::move(arg);
    return Init_RobotSentryStatus_team_17mm_fire_remaining(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_reserved
{
public:
  explicit Init_RobotSentryStatus_reserved(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_is_out_of_combat reserved(::roborts_msgs::msg::RobotSentryStatus::_reserved_type arg)
  {
    msg_.reserved = std::move(arg);
    return Init_RobotSentryStatus_is_out_of_combat(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_immediate_revive_cost
{
public:
  explicit Init_RobotSentryStatus_immediate_revive_cost(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_reserved immediate_revive_cost(::roborts_msgs::msg::RobotSentryStatus::_immediate_revive_cost_type arg)
  {
    msg_.immediate_revive_cost = std::move(arg);
    return Init_RobotSentryStatus_reserved(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_can_exchange_immediate_revive
{
public:
  explicit Init_RobotSentryStatus_can_exchange_immediate_revive(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_immediate_revive_cost can_exchange_immediate_revive(::roborts_msgs::msg::RobotSentryStatus::_can_exchange_immediate_revive_type arg)
  {
    msg_.can_exchange_immediate_revive = std::move(arg);
    return Init_RobotSentryStatus_immediate_revive_cost(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_can_confirm_free_revive
{
public:
  explicit Init_RobotSentryStatus_can_confirm_free_revive(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_can_exchange_immediate_revive can_confirm_free_revive(::roborts_msgs::msg::RobotSentryStatus::_can_confirm_free_revive_type arg)
  {
    msg_.can_confirm_free_revive = std::move(arg);
    return Init_RobotSentryStatus_can_exchange_immediate_revive(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_remote_health_exchange_count
{
public:
  explicit Init_RobotSentryStatus_remote_health_exchange_count(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_can_confirm_free_revive remote_health_exchange_count(::roborts_msgs::msg::RobotSentryStatus::_remote_health_exchange_count_type arg)
  {
    msg_.remote_health_exchange_count = std::move(arg);
    return Init_RobotSentryStatus_can_confirm_free_revive(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_remote_fire_exchange_count
{
public:
  explicit Init_RobotSentryStatus_remote_fire_exchange_count(::roborts_msgs::msg::RobotSentryStatus & msg)
  : msg_(msg)
  {}
  Init_RobotSentryStatus_remote_health_exchange_count remote_fire_exchange_count(::roborts_msgs::msg::RobotSentryStatus::_remote_fire_exchange_count_type arg)
  {
    msg_.remote_fire_exchange_count = std::move(arg);
    return Init_RobotSentryStatus_remote_health_exchange_count(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

class Init_RobotSentryStatus_allowed_fire_count
{
public:
  Init_RobotSentryStatus_allowed_fire_count()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_RobotSentryStatus_remote_fire_exchange_count allowed_fire_count(::roborts_msgs::msg::RobotSentryStatus::_allowed_fire_count_type arg)
  {
    msg_.allowed_fire_count = std::move(arg);
    return Init_RobotSentryStatus_remote_fire_exchange_count(msg_);
  }

private:
  ::roborts_msgs::msg::RobotSentryStatus msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::RobotSentryStatus>()
{
  return roborts_msgs::msg::builder::Init_RobotSentryStatus_allowed_fire_count();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__BUILDER_HPP_
