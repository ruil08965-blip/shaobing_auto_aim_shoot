// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__BUILDER_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/msg/detail/game_zone_array__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace msg
{

namespace builder
{

class Init_GameZoneArray_zone
{
public:
  Init_GameZoneArray_zone()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::roborts_msgs::msg::GameZoneArray zone(::roborts_msgs::msg::GameZoneArray::_zone_type arg)
  {
    msg_.zone = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::msg::GameZoneArray msg_;
};

}  // namespace builder

}  // namespace msg

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::msg::GameZoneArray>()
{
  return roborts_msgs::msg::builder::Init_GameZoneArray_zone();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__BUILDER_HPP_
