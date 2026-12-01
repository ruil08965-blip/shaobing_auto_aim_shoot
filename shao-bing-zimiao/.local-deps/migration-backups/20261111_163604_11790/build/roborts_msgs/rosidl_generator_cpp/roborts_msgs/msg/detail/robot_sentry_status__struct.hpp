// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__RobotSentryStatus __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__RobotSentryStatus __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct RobotSentryStatus_
{
  using Type = RobotSentryStatus_<ContainerAllocator>;

  explicit RobotSentryStatus_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->allowed_fire_count = 0ul;
      this->remote_fire_exchange_count = 0;
      this->remote_health_exchange_count = 0;
      this->can_confirm_free_revive = false;
      this->can_exchange_immediate_revive = false;
      this->immediate_revive_cost = 0;
      this->reserved = 0;
      this->is_out_of_combat = false;
      this->team_17mm_fire_remaining = 0;
      this->reserved_1 = 0;
    }
  }

  explicit RobotSentryStatus_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->allowed_fire_count = 0ul;
      this->remote_fire_exchange_count = 0;
      this->remote_health_exchange_count = 0;
      this->can_confirm_free_revive = false;
      this->can_exchange_immediate_revive = false;
      this->immediate_revive_cost = 0;
      this->reserved = 0;
      this->is_out_of_combat = false;
      this->team_17mm_fire_remaining = 0;
      this->reserved_1 = 0;
    }
  }

  // field types and members
  using _allowed_fire_count_type =
    uint32_t;
  _allowed_fire_count_type allowed_fire_count;
  using _remote_fire_exchange_count_type =
    uint8_t;
  _remote_fire_exchange_count_type remote_fire_exchange_count;
  using _remote_health_exchange_count_type =
    uint8_t;
  _remote_health_exchange_count_type remote_health_exchange_count;
  using _can_confirm_free_revive_type =
    bool;
  _can_confirm_free_revive_type can_confirm_free_revive;
  using _can_exchange_immediate_revive_type =
    bool;
  _can_exchange_immediate_revive_type can_exchange_immediate_revive;
  using _immediate_revive_cost_type =
    uint16_t;
  _immediate_revive_cost_type immediate_revive_cost;
  using _reserved_type =
    uint8_t;
  _reserved_type reserved;
  using _is_out_of_combat_type =
    bool;
  _is_out_of_combat_type is_out_of_combat;
  using _team_17mm_fire_remaining_type =
    uint16_t;
  _team_17mm_fire_remaining_type team_17mm_fire_remaining;
  using _reserved_1_type =
    uint8_t;
  _reserved_1_type reserved_1;

  // setters for named parameter idiom
  Type & set__allowed_fire_count(
    const uint32_t & _arg)
  {
    this->allowed_fire_count = _arg;
    return *this;
  }
  Type & set__remote_fire_exchange_count(
    const uint8_t & _arg)
  {
    this->remote_fire_exchange_count = _arg;
    return *this;
  }
  Type & set__remote_health_exchange_count(
    const uint8_t & _arg)
  {
    this->remote_health_exchange_count = _arg;
    return *this;
  }
  Type & set__can_confirm_free_revive(
    const bool & _arg)
  {
    this->can_confirm_free_revive = _arg;
    return *this;
  }
  Type & set__can_exchange_immediate_revive(
    const bool & _arg)
  {
    this->can_exchange_immediate_revive = _arg;
    return *this;
  }
  Type & set__immediate_revive_cost(
    const uint16_t & _arg)
  {
    this->immediate_revive_cost = _arg;
    return *this;
  }
  Type & set__reserved(
    const uint8_t & _arg)
  {
    this->reserved = _arg;
    return *this;
  }
  Type & set__is_out_of_combat(
    const bool & _arg)
  {
    this->is_out_of_combat = _arg;
    return *this;
  }
  Type & set__team_17mm_fire_remaining(
    const uint16_t & _arg)
  {
    this->team_17mm_fire_remaining = _arg;
    return *this;
  }
  Type & set__reserved_1(
    const uint8_t & _arg)
  {
    this->reserved_1 = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__RobotSentryStatus
    std::shared_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__RobotSentryStatus
    std::shared_ptr<roborts_msgs::msg::RobotSentryStatus_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const RobotSentryStatus_ & other) const
  {
    if (this->allowed_fire_count != other.allowed_fire_count) {
      return false;
    }
    if (this->remote_fire_exchange_count != other.remote_fire_exchange_count) {
      return false;
    }
    if (this->remote_health_exchange_count != other.remote_health_exchange_count) {
      return false;
    }
    if (this->can_confirm_free_revive != other.can_confirm_free_revive) {
      return false;
    }
    if (this->can_exchange_immediate_revive != other.can_exchange_immediate_revive) {
      return false;
    }
    if (this->immediate_revive_cost != other.immediate_revive_cost) {
      return false;
    }
    if (this->reserved != other.reserved) {
      return false;
    }
    if (this->is_out_of_combat != other.is_out_of_combat) {
      return false;
    }
    if (this->team_17mm_fire_remaining != other.team_17mm_fire_remaining) {
      return false;
    }
    if (this->reserved_1 != other.reserved_1) {
      return false;
    }
    return true;
  }
  bool operator!=(const RobotSentryStatus_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct RobotSentryStatus_

// alias to use template instance with default allocator
using RobotSentryStatus =
  roborts_msgs::msg::RobotSentryStatus_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SENTRY_STATUS__STRUCT_HPP_
