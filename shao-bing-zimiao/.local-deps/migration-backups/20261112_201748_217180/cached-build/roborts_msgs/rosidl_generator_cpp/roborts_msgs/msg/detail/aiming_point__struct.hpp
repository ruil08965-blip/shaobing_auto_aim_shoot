// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/AimingPoint.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__AimingPoint __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__AimingPoint __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct AimingPoint_
{
  using Type = AimingPoint_<ContainerAllocator>;

  explicit AimingPoint_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->aim_x = 0.0;
      this->aim_y = 0.0;
      this->aim_z = 0.0;
    }
  }

  explicit AimingPoint_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->aim_x = 0.0;
      this->aim_y = 0.0;
      this->aim_z = 0.0;
    }
  }

  // field types and members
  using _aim_x_type =
    double;
  _aim_x_type aim_x;
  using _aim_y_type =
    double;
  _aim_y_type aim_y;
  using _aim_z_type =
    double;
  _aim_z_type aim_z;

  // setters for named parameter idiom
  Type & set__aim_x(
    const double & _arg)
  {
    this->aim_x = _arg;
    return *this;
  }
  Type & set__aim_y(
    const double & _arg)
  {
    this->aim_y = _arg;
    return *this;
  }
  Type & set__aim_z(
    const double & _arg)
  {
    this->aim_z = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::AimingPoint_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::AimingPoint_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::AimingPoint_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::AimingPoint_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__AimingPoint
    std::shared_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__AimingPoint
    std::shared_ptr<roborts_msgs::msg::AimingPoint_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const AimingPoint_ & other) const
  {
    if (this->aim_x != other.aim_x) {
      return false;
    }
    if (this->aim_y != other.aim_y) {
      return false;
    }
    if (this->aim_z != other.aim_z) {
      return false;
    }
    return true;
  }
  bool operator!=(const AimingPoint_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct AimingPoint_

// alias to use template instance with default allocator
using AimingPoint =
  roborts_msgs::msg::AimingPoint_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__AIMING_POINT__STRUCT_HPP_
