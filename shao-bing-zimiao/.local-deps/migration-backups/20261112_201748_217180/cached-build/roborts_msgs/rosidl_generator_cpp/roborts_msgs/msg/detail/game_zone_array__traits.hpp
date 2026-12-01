// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/game_zone_array__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

// Include directives for member types
// Member 'zone'
#include "roborts_msgs/msg/detail/game_zone__traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const GameZoneArray & msg,
  std::ostream & out)
{
  out << "{";
  // member: zone
  {
    if (msg.zone.size() == 0) {
      out << "zone: []";
    } else {
      out << "zone: [";
      size_t pending_items = msg.zone.size();
      for (auto item : msg.zone) {
        to_flow_style_yaml(item, out);
        if (--pending_items > 0) {
          out << ", ";
        }
      }
      out << "]";
    }
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const GameZoneArray & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: zone
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    if (msg.zone.size() == 0) {
      out << "zone: []\n";
    } else {
      out << "zone:\n";
      for (auto item : msg.zone) {
        if (indentation > 0) {
          out << std::string(indentation, ' ');
        }
        out << "-\n";
        to_block_style_yaml(item, out, indentation + 2);
      }
    }
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const GameZoneArray & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::GameZoneArray & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::GameZoneArray & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::GameZoneArray>()
{
  return "roborts_msgs::msg::GameZoneArray";
}

template<>
inline const char * name<roborts_msgs::msg::GameZoneArray>()
{
  return "roborts_msgs/msg/GameZoneArray";
}

template<>
struct has_fixed_size<roborts_msgs::msg::GameZoneArray>
  : std::integral_constant<bool, has_fixed_size<roborts_msgs::msg::GameZone>::value> {};

template<>
struct has_bounded_size<roborts_msgs::msg::GameZoneArray>
  : std::integral_constant<bool, has_bounded_size<roborts_msgs::msg::GameZone>::value> {};

template<>
struct is_message<roborts_msgs::msg::GameZoneArray>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__TRAITS_HPP_
