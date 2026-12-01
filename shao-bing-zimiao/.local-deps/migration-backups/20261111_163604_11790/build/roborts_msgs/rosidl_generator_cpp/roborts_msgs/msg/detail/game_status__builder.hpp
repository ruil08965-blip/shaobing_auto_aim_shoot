// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GameStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/game_status__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GameStatus_remaining_time
{
public:
  explicit Init_GameStatus_remaining_time(::roborts_msgs::msg::GameStatus & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::GameStatus remaining_time(::roborts_msgs::msg::GameStatus::_remaining_time_type arg)
  {
    msg_.remaining_time = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GameStatus msg_;
};

class Init_GameStatus_game_status
{
public:
  Init_GameStatus_game_status()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_GameStatus_remaining_time game_status(::roborts_msgs::msg::GameStatus::_game_status_type arg)
  {
    msg_.game_status = std::move(arg);
    return Init_GameStatus_remaining_time(msg_);
  }

private:
  ::roborts_msgs::msg::GameStatus msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GameStatus>()
{
  return roborts_msgs::msg::builder::Init_GameStatus_game_status();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__BUILDER_HPP_
