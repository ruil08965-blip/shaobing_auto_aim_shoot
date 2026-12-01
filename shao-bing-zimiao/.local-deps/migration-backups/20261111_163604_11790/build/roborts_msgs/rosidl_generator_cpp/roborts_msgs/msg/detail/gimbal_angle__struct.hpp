// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/GimbalAngle.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__GimbalAngle __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__GimbalAngle __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct GimbalAngle_
{
  using Type = GimbalAngle_<ContainerAllocator>;

  explicit GimbalAngle_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->yaw_mode = false;
      this->pitch_mode = false;
      this->yaw_angle = 0.0;
      this->pitch_angle = 0.0;
    }
  }

  explicit GimbalAngle_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->yaw_mode = false;
      this->pitch_mode = false;
      this->yaw_angle = 0.0;
      this->pitch_angle = 0.0;
    }
  }

  // field types and members
  using _yaw_mode_type =
    bool;
  _yaw_mode_type yaw_mode;
  using _pitch_mode_type =
    bool;
  _pitch_mode_type pitch_mode;
  using _yaw_angle_type =
    double;
  _yaw_angle_type yaw_angle;
  using _pitch_angle_type =
    double;
  _pitch_angle_type pitch_angle;

  // setters for named parameter idiom
  Type & set__yaw_mode(
    const bool & _arg)
  {
    this->yaw_mode = _arg;
    return *this;
  }
  Type & set__pitch_mode(
    const bool & _arg)
  {
    this->pitch_mode = _arg;
    return *this;
  }
  Type & set__yaw_angle(
    const double & _arg)
  {
    this->yaw_angle = _arg;
    return *this;
  }
  Type & set__pitch_angle(
    const double & _arg)
  {
    this->pitch_angle = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::GimbalAngle_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::GimbalAngle_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GimbalAngle_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GimbalAngle_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__GimbalAngle
    std::shared_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__GimbalAngle
    std::shared_ptr<roborts_msgs::msg::GimbalAngle_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const GimbalAngle_ & other) const
  {
    if (this->yaw_mode != other.yaw_mode) {
      return false;
    }
    if (this->pitch_mode != other.pitch_mode) {
      return false;
    }
    if (this->yaw_angle != other.yaw_angle) {
      return false;
    }
    if (this->pitch_angle != other.pitch_angle) {
      return false;
    }
    return true;
  }
  bool operator!=(const GimbalAngle_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct GimbalAngle_

// alias to use template instance with default allocator
using GimbalAngle =
  roborts_msgs::msg::GimbalAngle_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GIMBAL_ANGLE__STRUCT_HPP_
