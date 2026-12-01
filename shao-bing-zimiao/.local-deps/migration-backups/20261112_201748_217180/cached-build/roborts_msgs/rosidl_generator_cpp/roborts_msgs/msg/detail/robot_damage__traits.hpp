// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/RobotDamage.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/robot_damage__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const RobotDamage & msg,
  std::ostream & out)
{
  out << "{";
  // member: damage_type
  {
    out << "damage_type: ";
    rosidl_generator_traits::value_to_yaml(msg.damage_type, out);
    out << ", ";
  }

  // member: damage_source
  {
    out << "damage_source: ";
    rosidl_generator_traits::value_to_yaml(msg.damage_source, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const RobotDamage & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: damage_type
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "damage_type: ";
    rosidl_generator_traits::value_to_yaml(msg.damage_type, out);
    out << "\n";
  }

  // member: damage_source
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "damage_source: ";
    rosidl_generator_traits::value_to_yaml(msg.damage_source, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const RobotDamage & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::RobotDamage & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::RobotDamage & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::RobotDamage>()
{
  return "roborts_msgs::msg::RobotDamage";
}

template<>
inline const char * name<roborts_msgs::msg::RobotDamage>()
{
  return "roborts_msgs/msg/RobotDamage";
}

template<>
struct has_fixed_size<roborts_msgs::msg::RobotDamage>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::RobotDamage>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::RobotDamage>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__TRAITS_HPP_
