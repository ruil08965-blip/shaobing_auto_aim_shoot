// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:srv/FricWhl.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__BUILDER_HPP_
#define ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/srv/detail/fric_whl__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace srv
{

namespace builder
{

class Init_FricWhl_Request_open
{
public:
  Init_FricWhl_Request_open()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::roborts_msgs::srv::FricWhl_Request open(::roborts_msgs::srv::FricWhl_Request::_open_type arg)
  {
    msg_.open = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::srv::FricWhl_Request msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::srv::FricWhl_Request>()
{
  return roborts_msgs::srv::builder::Init_FricWhl_Request_open();
}

}  // namespace roborts_msgs


namespace roborts_msgs
{

namespace srv
{

namespace builder
{

class Init_FricWhl_Response_received
{
public:
  Init_FricWhl_Response_received()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::roborts_msgs::srv::FricWhl_Response received(::roborts_msgs::srv::FricWhl_Response::_received_type arg)
  {
    msg_.received = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::srv::FricWhl_Response msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::srv::FricWhl_Response>()
{
  return roborts_msgs::srv::builder::Init_FricWhl_Response_received();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__BUILDER_HPP_
