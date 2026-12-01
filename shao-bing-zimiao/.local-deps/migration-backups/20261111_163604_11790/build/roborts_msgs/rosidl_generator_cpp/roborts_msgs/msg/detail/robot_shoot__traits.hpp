// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/RobotShoot.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/robot_shoot__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const RobotShoot & msg,
  std::ostream & out)
{
  out << "{";
  // member: frequency
  {
    out << "frequency: ";
    rosidl_generator_traits::value_to_yaml(msg.frequency, out);
    out << ", ";
  }

  // member: speed
  {
    out << "speed: ";
    rosidl_generator_traits::value_to_yaml(msg.speed, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const RobotShoot & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: frequency
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "frequency: ";
    rosidl_generator_traits::value_to_yaml(msg.frequency, out);
    out << "\n";
  }

  // member: speed
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "speed: ";
    rosidl_generator_traits::value_to_yaml(msg.speed, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const RobotShoot & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::RobotShoot & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::RobotShoot & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::RobotShoot>()
{
  return "roborts_msgs::msg::RobotShoot";
}

template<>
inline const char * name<roborts_msgs::msg::RobotShoot>()
{
  return "roborts_msgs/msg/RobotShoot";
}

template<>
struct has_fixed_size<roborts_msgs::msg::RobotShoot>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::RobotShoot>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::RobotShoot>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__TRAITS_HPP_
