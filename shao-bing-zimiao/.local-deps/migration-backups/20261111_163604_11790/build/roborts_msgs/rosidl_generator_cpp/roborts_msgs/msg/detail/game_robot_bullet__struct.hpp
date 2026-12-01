// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/GameRobotBullet.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__GameRobotBullet __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__GameRobotBullet __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct GameRobotBullet_
{
  using Type = GameRobotBullet_<ContainerAllocator>;

  explicit GameRobotBullet_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->red1 = 0;
      this->red2 = 0;
      this->blue1 = 0;
      this->blue2 = 0;
    }
  }

  explicit GameRobotBullet_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->red1 = 0;
      this->red2 = 0;
      this->blue1 = 0;
      this->blue2 = 0;
    }
  }

  // field types and members
  using _red1_type =
    uint16_t;
  _red1_type red1;
  using _red2_type =
    uint16_t;
  _red2_type red2;
  using _blue1_type =
    uint16_t;
  _blue1_type blue1;
  using _blue2_type =
    uint16_t;
  _blue2_type blue2;

  // setters for named parameter idiom
  Type & set__red1(
    const uint16_t & _arg)
  {
    this->red1 = _arg;
    return *this;
  }
  Type & set__red2(
    const uint16_t & _arg)
  {
    this->red2 = _arg;
    return *this;
  }
  Type & set__blue1(
    const uint16_t & _arg)
  {
    this->blue1 = _arg;
    return *this;
  }
  Type & set__blue2(
    const uint16_t & _arg)
  {
    this->blue2 = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::GameRobotBullet_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::GameRobotBullet_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameRobotBullet_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameRobotBullet_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__GameRobotBullet
    std::shared_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__GameRobotBullet
    std::shared_ptr<roborts_msgs::msg::GameRobotBullet_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const GameRobotBullet_ & other) const
  {
    if (this->red1 != other.red1) {
      return false;
    }
    if (this->red2 != other.red2) {
      return false;
    }
    if (this->blue1 != other.blue1) {
      return false;
    }
    if (this->blue2 != other.blue2) {
      return false;
    }
    return true;
  }
  bool operator!=(const GameRobotBullet_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct GameRobotBullet_

// alias to use template instance with default allocator
using GameRobotBullet =
  roborts_msgs::msg::GameRobotBullet_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ROBOT_BULLET__STRUCT_HPP_
