// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/AimingPoint.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/aiming_point__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const AimingPoint & msg,
  std::ostream & out)
{
  out << "{";
  // member: aim_x
  {
    out << "aim_x: ";
    rosidl_generator_traits::value_to_yaml(msg.aim_x, out);
    out << ", ";
  }

  // member: aim_y
  {
    out << "aim_y: ";
    rosidl_generator_traits::value_to_yaml(msg.aim_y, out);
    out << ", ";
  }

  // member: aim_z
  {
    out << "aim_z: ";
    rosidl_generator_traits::value_to_yaml(msg.aim_z, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const AimingPoint & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: aim_x
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "aim_x: ";
    rosidl_generator_traits::value_to_yaml(msg.aim_x, out);
    out << "\n";
  }

  // member: aim_y
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "aim_y: ";
    rosidl_generator_traits::value_to_yaml(msg.aim_y, out);
    out << "\n";
  }

  // member: aim_z
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "aim_z: ";
    rosidl_generator_traits::value_to_yaml(msg.aim_z, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const AimingPoint & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::AimingPoint & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::AimingPoint & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::AimingPoint>()
{
  return "roborts_msgs::msg::AimingPoint";
}

template<>
inline const char * name<roborts_msgs::msg::AimingPoint>()
{
  return "roborts_msgs/msg/AimingPoint";
}

template<>
struct has_fixed_size<roborts_msgs::msg::AimingPoint>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::AimingPoint>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::AimingPoint>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__TRAITS_HPP_
