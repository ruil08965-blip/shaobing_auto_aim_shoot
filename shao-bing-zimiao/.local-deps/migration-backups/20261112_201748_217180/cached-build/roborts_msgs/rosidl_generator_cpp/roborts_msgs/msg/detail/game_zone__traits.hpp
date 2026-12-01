// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/GameZone.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/game_zone__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const GameZone & msg,
  std::ostream & out)
{
  out << "{";
  // member: type
  {
    out << "type: ";
    rosidl_generator_traits::value_to_yaml(msg.type, out);
    out << ", ";
  }

  // member: active
  {
    out << "active: ";
    rosidl_generator_traits::value_to_yaml(msg.active, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const GameZone & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: type
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "type: ";
    rosidl_generator_traits::value_to_yaml(msg.type, out);
    out << "\n";
  }

  // member: active
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "active: ";
    rosidl_generator_traits::value_to_yaml(msg.active, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const GameZone & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::GameZone & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::GameZone & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::GameZone>()
{
  return "roborts_msgs::msg::GameZone";
}

template<>
inline const char * name<roborts_msgs::msg::GameZone>()
{
  return "roborts_msgs/msg/GameZone";
}

template<>
struct has_fixed_size<roborts_msgs::msg::GameZone>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::GameZone>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::GameZone>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__TRAITS_HPP_
