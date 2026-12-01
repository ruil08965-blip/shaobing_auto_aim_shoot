// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/RobotHeat.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__RobotHeat __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__RobotHeat __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct RobotHeat_
{
  using Type = RobotHeat_<ContainerAllocator>;

  explicit RobotHeat_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->buffer_energy = 0;
      this->shooter_17mm_barrel_heat = 0;
      this->shooter_42mm_barrel_heat = 0;
    }
  }

  explicit RobotHeat_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->buffer_energy = 0;
      this->shooter_17mm_barrel_heat = 0;
      this->shooter_42mm_barrel_heat = 0;
    }
  }

  // field types and members
  using _buffer_energy_type =
    uint16_t;
  _buffer_energy_type buffer_energy;
  using _shooter_17mm_barrel_heat_type =
    uint16_t;
  _shooter_17mm_barrel_heat_type shooter_17mm_barrel_heat;
  using _shooter_42mm_barrel_heat_type =
    uint16_t;
  _shooter_42mm_barrel_heat_type shooter_42mm_barrel_heat;

  // setters for named parameter idiom
  Type & set__buffer_energy(
    const uint16_t & _arg)
  {
    this->buffer_energy = _arg;
    return *this;
  }
  Type & set__shooter_17mm_barrel_heat(
    const uint16_t & _arg)
  {
    this->shooter_17mm_barrel_heat = _arg;
    return *this;
  }
  Type & set__shooter_42mm_barrel_heat(
    const uint16_t & _arg)
  {
    this->shooter_42mm_barrel_heat = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::RobotHeat_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::RobotHeat_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotHeat_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotHeat_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__RobotHeat
    std::shared_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__RobotHeat
    std::shared_ptr<roborts_msgs::msg::RobotHeat_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const RobotHeat_ & other) const
  {
    if (this->buffer_energy != other.buffer_energy) {
      return false;
    }
    if (this->shooter_17mm_barrel_heat != other.shooter_17mm_barrel_heat) {
      return false;
    }
    if (this->shooter_42mm_barrel_heat != other.shooter_42mm_barrel_heat) {
      return false;
    }
    return true;
  }
  bool operator!=(const RobotHeat_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct RobotHeat_

// alias to use template instance with default allocator
using RobotHeat =
  roborts_msgs::msg::RobotHeat_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_HEAT__STRUCT_HPP_
