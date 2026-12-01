// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GameResult.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_RESULT__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_RESULT__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/game_result__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GameResult_result
{
public:
  Init_GameResult_result()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::roborts_msgs::msg::GameResult result(::roborts_msgs::msg::GameResult::_result_type arg)
  {
    msg_.result = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GameResult msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GameResult>()
{
  return roborts_msgs::msg::builder::Init_GameResult_result();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_RESULT__BUILDER_HPP_
