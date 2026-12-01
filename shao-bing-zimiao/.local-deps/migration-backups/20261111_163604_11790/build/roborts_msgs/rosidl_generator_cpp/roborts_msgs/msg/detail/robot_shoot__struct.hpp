// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/RobotShoot.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__RobotShoot __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__RobotShoot __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct RobotShoot_
{
  using Type = RobotShoot_<ContainerAllocator>;

  explicit RobotShoot_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->frequency = 0;
      this->speed = 0.0;
    }
  }

  explicit RobotShoot_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->frequency = 0;
      this->speed = 0.0;
    }
  }

  // field types and members
  using _frequency_type =
    uint8_t;
  _frequency_type frequency;
  using _speed_type =
    double;
  _speed_type speed;

  // setters for named parameter idiom
  Type & set__frequency(
    const uint8_t & _arg)
  {
    this->frequency = _arg;
    return *this;
  }
  Type & set__speed(
    const double & _arg)
  {
    this->speed = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::RobotShoot_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::RobotShoot_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotShoot_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotShoot_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__RobotShoot
    std::shared_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__RobotShoot
    std::shared_ptr<roborts_msgs::msg::RobotShoot_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const RobotShoot_ & other) const
  {
    if (this->frequency != other.frequency) {
      return false;
    }
    if (this->speed != other.speed) {
      return false;
    }
    return true;
  }
  bool operator!=(const RobotShoot_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct RobotShoot_

// alias to use template instance with default allocator
using RobotShoot =
  roborts_msgs::msg::RobotShoot_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_SHOOT__STRUCT_HPP_
