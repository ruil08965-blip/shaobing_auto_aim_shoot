// generated from rosidl_generator_cpp/resource/idl__traits.hpp.em
// with input from roborts_msgs:srv/FricWhl.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__TRAITS_HPP_
#define ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__TRAITS_HPP_

#include <stdint.h>

#include <sstream>
#include <string>
#include <type_traits>

#include "roborts_msgs/srv/detail/fric_whl__struct.hpp"
#include "rosidl_runtime_cpp/traits.hpp"

namespace roborts_msgs
{

namespace srv
{

inline void to_flow_style_yaml(
  const FricWhl_Request & msg,
  std::ostream & out)
{
  out << "{";
  // member: open
  {
    out << "open: ";
    rosidl_generator_traits::value_to_yaml(msg.open, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const FricWhl_Request & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: open
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "open: ";
    rosidl_generator_traits::value_to_yaml(msg.open, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const FricWhl_Request & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace srv

}  // namespace roborts_msgs

namespace rosidl_generator_traits
{

[[deprecated("use roborts_msgs::srv::to_block_style_yaml() instead")]]
inline void to_yaml(
  const roborts_msgs::srv::FricWhl_Request & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::srv::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::srv::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::srv::FricWhl_Request & msg)
{
  return roborts_msgs::srv::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::srv::FricWhl_Request>()
{
  return "roborts_msgs::srv::FricWhl_Request";
}

template<>
inline const char * name<roborts_msgs::srv::FricWhl_Request>()
{
  return "roborts_msgs/srv/FricWhl_Request";
}

template<>
struct has_fixed_size<roborts_msgs::srv::FricWhl_Request>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::srv::FricWhl_Request>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::srv::FricWhl_Request>
  : std::true_type {};

}  // namespace rosidl_generator_traits

namespace roborts_msgs
{

namespace srv
{

inline void to_flow_style_yaml(
  const FricWhl_Response & msg,
  std::ostream & out)
{
  out << "{";
  // member: received
  {
    out << "received: ";
    rosidl_generator_traits::value_to_yaml(msg.received, out);
  }
  out << "}";
}  // NOLINT(readability/fn_size)

inline void to_block_style_yaml(
  const FricWhl_Response & msg,
  std::ostream & out, size_t indentation = 0)
{
  // member: received
  {
    if (indentation > 0) {
      out << std::string(indentation, ' ');
    }
    out << "received: ";
    rosidl_generator_traits::value_to_yaml(msg.received, out);
    out << "\n";
  }
}  // NOLINT(readability/fn_size)

inline std::string to_yaml(const FricWhl_Response & msg, bool use_flow_style = false)
{
  std::ostringstream out;
  if (use_flow_style) {
    to_flow_style_yaml(msg, out);
  } else {
    to_block_style_yaml(msg, out);
  }
  return out.str();
}

}  // namespace srv

}  // namespace roborts_msgs

namespace rosidl_generator_traits
{

[[deprecated("use roborts_msgs::srv::to_block_style_yaml() instead")]]
inline void to_yaml(
  const roborts_msgs::srv::FricWhl_Response & msg,
  std::ostream & out, size_t indentation = 0)
{
  roborts_msgs::srv::to_block_style_yaml(msg, out, indentation);
}

[[deprecated("use roborts_msgs::srv::to_yaml() instead")]]
inline std::string to_yaml(const roborts_msgs::srv::FricWhl_Response & msg)
{
  return roborts_msgs::srv::to_yaml(msg);
}

template<>
inline const char * data_type<roborts_msgs::srv::FricWhl_Response>()
{
  return "roborts_msgs::srv::FricWhl_Response";
}

template<>
inline const char * name<roborts_msgs::srv::FricWhl_Response>()
{
  return "roborts_msgs/srv/FricWhl_Response";
}

template<>
struct has_fixed_size<roborts_msgs::srv::FricWhl_Response>
  : std::integral_constant<bool, true> {};

template<>
struct has_bounded_size<roborts_msgs::srv::FricWhl_Response>
  : std::integral_constant<bool, true> {};

template<>
struct is_message<roborts_msgs::srv::FricWhl_Response>
  : std::true_type {};

}  // namespace rosidl_generator_traits

namespace rosidl_generator_traits
{

template<>
inline const char * data_type<roborts_msgs::srv::FricWhl>()
{
  return "roborts_msgs::srv::FricWhl";
}

template<>
inline const char * name<roborts_msgs::srv::FricWhl>()
{
  return "roborts_msgs/srv/FricWhl";
}

template<>
struct has_fixed_size<roborts_msgs::srv::FricWhl>
  : std::integral_constant<
    bool,
    has_fixed_size<roborts_msgs::srv::FricWhl_Request>::value &&
    has_fixed_size<roborts_msgs::srv::FricWhl_Response>::value
  >
{
};

template<>
struct has_bounded_size<roborts_msgs::srv::FricWhl>
  : std::integral_constant<
    bool,
    has_bounded_size<roborts_msgs::srv::FricWhl_Request>::value &&
    has_bounded_size<roborts_msgs::srv::FricWhl_Response>::value
  >
{
};

template<>
struct is_service<roborts_msgs::srv::FricWhl>
  : std::true_type
{
};

template<>
struct is_service_request<roborts_msgs::srv::FricWhl_Request>
  : std::true_type
{
};

template<>
struct is_service_response<roborts_msgs::srv::FricWhl_Response>
  : std::true_type
{
};

}  // namespace rosidl_generator_traits

#endif  // ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__TRAITS_HPP_
