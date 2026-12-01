// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/GameRobotBullet.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/game_robot_bullet__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const GameRobotBullet & msg,
  std::ostream & out)
{
  out << "{";
  // member: red1
  {
    out << "red1: ";
    rosidl_generator_traits::value_to_yaml(msg.red1, out);
    out << ", ";
  }

  // member: red2
  {
    out << "red2: ";
    rosidl_generator_traits::value_to_yaml(msg.red2, out);
    out << ", ";
  }

  // member: blue1
  {
    out << "blue1: ";
    rosidl_generator_traits::value_to_yaml(msg.blue1, out);
    out << ", ";
  }

  // member: blue2
  {
    out << "blue2: ";
    rosidl_generator_traits::value_to_yaml(msg.blue2, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const GameRobotBullet & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: red1
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "red1: ";
    rosidl_generator_traits::value_to_yaml(msg.red1, out);
    out << "\n";
  }

  // member: red2
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "red2: ";
    rosidl_generator_traits::value_to_yaml(msg.red2, out);
    out << "\n";
  }

  // member: blue1
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "blue1: ";
    rosidl_generator_traits::value_to_yaml(msg.blue1, out);
    out << "\n";
  }

  // member: blue2
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "blue2: ";
    rosidl_generator_traits::value_to_yaml(msg.blue2, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const GameRobotBullet & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace msg

}  // namespace roborts_msgs

namespace rosidl_generator_traits
{

[[deprecated("use roborts_msgs::msg::to_block_style_yaml() instead")]]
inline void to_yaml(
  const roborts_msgs::msg::GameRobotBullet & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::GameRobotBullet & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::GameRobotBullet>()
{
  return "roborts_msgs::msg::GameRobotBullet";
}

template<>
inline const char * name<roborts_msgs::msg::GameRobotBullet>()
{
  return "roborts_msgs/msg/GameRobotBullet";
}

template<>
struct has_fixed_size<roborts_msgs::msg::GameRobotBullet>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::GameRobotBullet>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::GameRobotBullet>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__TRAITS_HPP_
