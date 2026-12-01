// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/GimbalAngle.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/gimbal_angle__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const GimbalAngle & msg,
  std::ostream & out)
{
  out << "{";
  // member: yaw_mode
  {
    out << "yaw_mode: ";
    rosidl_generator_traits::value_to_yaml(msg.yaw_mode, out);
    out << ", ";
  }

  // member: pitch_mode
  {
    out << "pitch_mode: ";
    rosidl_generator_traits::value_to_yaml(msg.pitch_mode, out);
    out << ", ";
  }

  // member: yaw_angle
  {
    out << "yaw_angle: ";
    rosidl_generator_traits::value_to_yaml(msg.yaw_angle, out);
    out << ", ";
  }

  // member: pitch_angle
  {
    out << "pitch_angle: ";
    rosidl_generator_traits::value_to_yaml(msg.pitch_angle, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const GimbalAngle & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: yaw_mode
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "yaw_mode: ";
    rosidl_generator_traits::value_to_yaml(msg.yaw_mode, out);
    out << "\n";
  }

  // member: pitch_mode
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "pitch_mode: ";
    rosidl_generator_traits::value_to_yaml(msg.pitch_mode, out);
    out << "\n";
  }

  // member: yaw_angle
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "yaw_angle: ";
    rosidl_generator_traits::value_to_yaml(msg.yaw_angle, out);
    out << "\n";
  }

  // member: pitch_angle
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "pitch_angle: ";
    rosidl_generator_traits::value_to_yaml(msg.pitch_angle, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const GimbalAngle & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::GimbalAngle & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::GimbalAngle & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::GimbalAngle>()
{
  return "roborts_msgs::msg::GimbalAngle";
}

template<>
inline const char * name<roborts_msgs::msg::GimbalAngle>()
{
  return "roborts_msgs/msg/GimbalAngle";
}

template<>
struct has_fixed_size<roborts_msgs::msg::GimbalAngle>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::GimbalAngle>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::GimbalAngle>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__TRAITS_HPP_
