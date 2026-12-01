// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/GameRobotHP.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/game_robot_hp__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const GameRobotHP & msg,
  std::ostream & out)
{
  out << "{";
  // member: ally_1_robot_hp
  {
    out << "ally_1_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_1_robot_hp, out);
    out << ", ";
  }

  // member: ally_2_robot_hp
  {
    out << "ally_2_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_2_robot_hp, out);
    out << ", ";
  }

  // member: ally_3_robot_hp
  {
    out << "ally_3_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_3_robot_hp, out);
    out << ", ";
  }

  // member: ally_4_robot_hp
  {
    out << "ally_4_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_4_robot_hp, out);
    out << ", ";
  }

  // member: reserved
  {
    out << "reserved: ";
    rosidl_generator_traits::value_to_yaml(msg.reserved, out);
    out << ", ";
  }

  // member: ally_7_robot_hp
  {
    out << "ally_7_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_7_robot_hp, out);
    out << ", ";
  }

  // member: ally_outpost_hp
  {
    out << "ally_outpost_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_outpost_hp, out);
    out << ", ";
  }

  // member: ally_base_hp
  {
    out << "ally_base_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_base_hp, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const GameRobotHP & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: ally_1_robot_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_1_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_1_robot_hp, out);
    out << "\n";
  }

  // member: ally_2_robot_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_2_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_2_robot_hp, out);
    out << "\n";
  }

  // member: ally_3_robot_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_3_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_3_robot_hp, out);
    out << "\n";
  }

  // member: ally_4_robot_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_4_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_4_robot_hp, out);
    out << "\n";
  }

  // member: reserved
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "reserved: ";
    rosidl_generator_traits::value_to_yaml(msg.reserved, out);
    out << "\n";
  }

  // member: ally_7_robot_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_7_robot_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_7_robot_hp, out);
    out << "\n";
  }

  // member: ally_outpost_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_outpost_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_outpost_hp, out);
    out << "\n";
  }

  // member: ally_base_hp
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "ally_base_hp: ";
    rosidl_generator_traits::value_to_yaml(msg.ally_base_hp, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const GameRobotHP & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::GameRobotHP & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::GameRobotHP & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::GameRobotHP>()
{
  return "roborts_msgs::msg::GameRobotHP";
}

template<>
inline const char * name<roborts_msgs::msg::GameRobotHP>()
{
  return "roborts_msgs/msg/GameRobotHP";
}

template<>
struct has_fixed_size<roborts_msgs::msg::GameRobotHP>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::GameRobotHP>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::GameRobotHP>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_HP__TRAITS_HPP_
