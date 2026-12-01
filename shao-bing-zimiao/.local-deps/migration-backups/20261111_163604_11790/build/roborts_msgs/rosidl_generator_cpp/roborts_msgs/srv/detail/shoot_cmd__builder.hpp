// generated from rosidl_generator_cpp/resource/idl__builder.hpp.em
// with input from roborts_msgs:srv/ShootCmd.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__BUILDER_HPP_
#define ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__BUILDER_HPP_

#include <algorithm>
#include <utility>

#include "roborts_msgs/srv/detail/shoot_cmd__struct.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


namespace roborts_msgs
{

namespace srv
{

namespace builder
{

class Init_ShootCmd_Request_number
{
public:
  explicit Init_ShootCmd_Request_number(::roborts_msgs::srv::ShootCmd_Request & msg)
  : msg_(msg)
  {}
  ::roborts_msgs::srv::ShootCmd_Request number(::roborts_msgs::srv::ShootCmd_Request::_number_type arg)
  {
    msg_.number = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::srv::ShootCmd_Request msg_;
};

class Init_ShootCmd_Request_mode
{
public:
  Init_ShootCmd_Request_mode()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  Init_ShootCmd_Request_number mode(::roborts_msgs::srv::ShootCmd_Request::_mode_type arg)
  {
    msg_.mode = std::move(arg);
    return Init_ShootCmd_Request_number(msg_);
  }

private:
  ::roborts_msgs::srv::ShootCmd_Request msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::srv::ShootCmd_Request>()
{
  return roborts_msgs::srv::builder::Init_ShootCmd_Request_mode();
}

}  // namespace roborts_msgs


namespace roborts_msgs
{

namespace srv
{

namespace builder
{

class Init_ShootCmd_Response_received
{
public:
  Init_ShootCmd_Response_received()
  : msg_(::rosidl_runtime_cpp::MessageInitialization::SKIP)
  {}
  ::roborts_msgs::srv::ShootCmd_Response received(::roborts_msgs::srv::ShootCmd_Response::_received_type arg)
  {
    msg_.received = std::move(arg);
    return std::move(msg_);
  }

private:
  ::roborts_msgs::srv::ShootCmd_Response msg_;
};

}  // namespace builder

}  // namespace srv

template<typename MessageType>
auto build();

template<>
inline
auto build<::roborts_msgs::srv::ShootCmd_Response>()
{
  return roborts_msgs::srv::builder::Init_ShootCmd_Response_received();
}

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__BUILDER_HPP_
