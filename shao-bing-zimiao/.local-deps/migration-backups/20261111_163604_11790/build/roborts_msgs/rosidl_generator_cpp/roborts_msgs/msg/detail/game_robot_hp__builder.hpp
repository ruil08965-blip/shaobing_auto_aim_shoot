// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GameRobotHP.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/game_robot_hp__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GameRobotHP_ally_base_hp
{
public:
  explicit Init_GameRobotHP_ally_base_hp(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::msg::GameRobotHP ally_base_hp(::roborts_msgs::msg::GameRobotHP::_ally_base_hp_type arg)
  {
    msg_.ally_base_hp = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_ally_outpost_hp
{
public:
  explicit Init_GameRobotHP_ally_outpost_hp(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  Init_GameRobotHP_ally_base_hp ally_outpost_hp(::roborts_msgs::msg::GameRobotHP::_ally_outpost_hp_type arg)
  {
    msg_.ally_outpost_hp = std::move(arg);
    return Init_GameRobotHP_ally_base_hp(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_ally_7_robot_hp
{
public:
  explicit Init_GameRobotHP_ally_7_robot_hp(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  Init_GameRobotHP_ally_outpost_hp ally_7_robot_hp(::roborts_msgs::msg::GameRobotHP::_ally_7_robot_hp_type arg)
  {
    msg_.ally_7_robot_hp = std::move(arg);
    return Init_GameRobotHP_ally_outpost_hp(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_reserved
{
public:
  explicit Init_GameRobotHP_reserved(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  Init_GameRobotHP_ally_7_robot_hp reserved(::roborts_msgs::msg::GameRobotHP::_reserved_type arg)
  {
    msg_.reserved = std::move(arg);
    return Init_GameRobotHP_ally_7_robot_hp(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_ally_4_robot_hp
{
public:
  explicit Init_GameRobotHP_ally_4_robot_hp(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  Init_GameRobotHP_reserved ally_4_robot_hp(::roborts_msgs::msg::GameRobotHP::_ally_4_robot_hp_type arg)
  {
    msg_.ally_4_robot_hp = std::move(arg);
    return Init_GameRobotHP_reserved(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_ally_3_robot_hp
{
public:
  explicit Init_GameRobotHP_ally_3_robot_hp(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  Init_GameRobotHP_ally_4_robot_hp ally_3_robot_hp(::roborts_msgs::msg::GameRobotHP::_ally_3_robot_hp_type arg)
  {
    msg_.ally_3_robot_hp = std::move(arg);
    return Init_GameRobotHP_ally_4_robot_hp(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_ally_2_robot_hp
{
public:
  explicit Init_GameRobotHP_ally_2_robot_hp(::roborts_msgs::msg::GameRobotHP & msg)
  : msg_(msg)
  {}
  Init_GameRobotHP_ally_3_robot_hp ally_2_robot_hp(::roborts_msgs::msg::GameRobotHP::_ally_2_robot_hp_type arg)
  {
    msg_.ally_2_robot_hp = std::move(arg);
    return Init_GameRobotHP_ally_3_robot_hp(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

class Init_GameRobotHP_ally_1_robot_hp
{
public:
  Init_GameRobotHP_ally_1_robot_hp()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_GameRobotHP_ally_2_robot_hp ally_1_robot_hp(::roborts_msgs::msg::GameRobotHP::_ally_1_robot_hp_type arg)
  {
    msg_.ally_1_robot_hp = std::move(arg);
    return Init_GameRobotHP_ally_2_robot_hp(msg_);
  }

private:
  ::roborts_msgs::msg::GameRobotHP msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GameRobotHP>()
{
  return roborts_msgs::msg::builder::Init_GameRobotHP_ally_1_robot_hp();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__BUILDER_HPP_
