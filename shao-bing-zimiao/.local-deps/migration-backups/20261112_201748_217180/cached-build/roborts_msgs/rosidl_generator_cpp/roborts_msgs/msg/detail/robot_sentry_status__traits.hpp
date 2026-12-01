// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__TRAITS_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/msg/detail/robot_sentry_status__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace msg
{

inline void to_flow_style_yaml(
  const RobotSentryStatus & msg,
  std::ostream & out)
{
  out << "{";
  // member: allowed_fire_count
  {
    out << "allowed_fire_count: ";
    rosidl_generator_traits::value_to_yaml(msg.allowed_fire_count, out);
    out << ", ";
  }

  // member: remote_fire_exchange_count
  {
    out << "remote_fire_exchange_count: ";
    rosidl_generator_traits::value_to_yaml(msg.remote_fire_exchange_count, out);
    out << ", ";
  }

  // member: remote_health_exchange_count
  {
    out << "remote_health_exchange_count: ";
    rosidl_generator_traits::value_to_yaml(msg.remote_health_exchange_count, out);
    out << ", ";
  }

  // member: can_confirm_free_revive
  {
    out << "can_confirm_free_revive: ";
    rosidl_generator_traits::value_to_yaml(msg.can_confirm_free_revive, out);
    out << ", ";
  }

  // member: can_exchange_immediate_revive
  {
    out << "can_exchange_immediate_revive: ";
    rosidl_generator_traits::value_to_yaml(msg.can_exchange_immediate_revive, out);
    out << ", ";
  }

  // member: immediate_revive_cost
  {
    out << "immediate_revive_cost: ";
    rosidl_generator_traits::value_to_yaml(msg.immediate_revive_cost, out);
    out << ", ";
  }

  // member: reserved
  {
    out << "reserved: ";
    rosidl_generator_traits::value_to_yaml(msg.reserved, out);
    out << ", ";
  }

  // member: is_out_of_combat
  {
    out << "is_out_of_combat: ";
    rosidl_generator_traits::value_to_yaml(msg.is_out_of_combat, out);
    out << ", ";
  }

  // member: team_17mm_fire_remaining
  {
    out << "team_17mm_fire_remaining: ";
    rosidl_generator_traits::value_to_yaml(msg.team_17mm_fire_remaining, out);
    out << ", ";
  }

  // member: reserved_1
  {
    out << "reserved_1: ";
    rosidl_generator_traits::value_to_yaml(msg.reserved_1, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const RobotSentryStatus & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: allowed_fire_count
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "allowed_fire_count: ";
    rosidl_generator_traits::value_to_yaml(msg.allowed_fire_count, out);
    out << "\n";
  }

  // member: remote_fire_exchange_count
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "remote_fire_exchange_count: ";
    rosidl_generator_traits::value_to_yaml(msg.remote_fire_exchange_count, out);
    out << "\n";
  }

  // member: remote_health_exchange_count
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "remote_health_exchange_count: ";
    rosidl_generator_traits::value_to_yaml(msg.remote_health_exchange_count, out);
    out << "\n";
  }

  // member: can_confirm_free_revive
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "can_confirm_free_revive: ";
    rosidl_generator_traits::value_to_yaml(msg.can_confirm_free_revive, out);
    out << "\n";
  }

  // member: can_exchange_immediate_revive
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "can_exchange_immediate_revive: ";
    rosidl_generator_traits::value_to_yaml(msg.can_exchange_immediate_revive, out);
    out << "\n";
  }

  // member: immediate_revive_cost
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "immediate_revive_cost: ";
    rosidl_generator_traits::value_to_yaml(msg.immediate_revive_cost, out);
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

  // member: is_out_of_combat
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "is_out_of_combat: ";
    rosidl_generator_traits::value_to_yaml(msg.is_out_of_combat, out);
    out << "\n";
  }

  // member: team_17mm_fire_remaining
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "team_17mm_fire_remaining: ";
    rosidl_generator_traits::value_to_yaml(msg.team_17mm_fire_remaining, out);
    out << "\n";
  }

  // member: reserved_1
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "reserved_1: ";
    rosidl_generator_traits::value_to_yaml(msg.reserved_1, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const RobotSentryStatus & msg, bool use_flow_style = false)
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
  const roborts_msgs::msg::RobotSentryStatus & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::msg::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::msg::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::msg::RobotSentryStatus & msg)
{
  return roborts_msgs::msg::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::msg::RobotSentryStatus>()
{
  return "roborts_msgs::msg::RobotSentryStatus";
}

template<>
inline const char * name<roborts_msgs::msg::RobotSentryStatus>()
{
  return "roborts_msgs/msg/RobotSentryStatus";
}

template<>
struct has_fixed_size<roborts_msgs::msg::RobotSentryStatus>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::msg::RobotSentryStatus>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::msg::RobotSentryStatus>
  : std::true_type {};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__TRAITS_HPP_
