// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GameRobotBullet.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/game_robot_bullet__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GameRobotBullet_blue2
{
public:
  explicit Init_GameRobotBullet_blue2(::roborts_msgs::msg::GameRobotBullet & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::GameRobotBullet blue2(::roborts_msgs::msg::GameRobotBullet::_blue2_type arg)
  {
    msg_.blue2 = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotBullet msg_;
};

class Init_GameRobotBullet_blue1
{
public:
  explicit Init_GameRobotBullet_blue1(::roborts_msgs::msg::GameRobotBullet & msg)
  : msg_(msg)
  {}
  Init_GameRobotBullet_blue2 blue1(::roborts_msgs::msg::GameRobotBullet::_blue1_type arg)
  {
    msg_.blue1 = std::move(arg);
    return Init_GameRobotBullet_blue2(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotBullet msg_;
};

class Init_GameRobotBullet_red2
{
public:
  explicit Init_GameRobotBullet_red2(::roborts_msgs::msg::GameRobotBullet & msg)
  : msg_(msg)
  {}
  Init_GameRobotBullet_blue1 red2(::roborts_msgs::msg::GameRobotBullet::_red2_type arg)
  {
    msg_.red2 = std::move(arg);
    return Init_GameRobotBullet_blue1(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotBullet msg_;
};

class Init_GameRobotBullet_red1
{
public:
  Init_GameRobotBullet_red1()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_GameRobotBullet_red2 red1(::roborts_msgs::msg::GameRobotBullet::_red1_type arg)
  {
    msg_.red1 = std::move(arg);
    return Init_GameRobotBullet_red2(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotBullet msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GameRobotBullet>()
{
  return roborts_msgs::msg::builder::Init_GameRobotBullet_red1();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__BUILDER_HPP_
