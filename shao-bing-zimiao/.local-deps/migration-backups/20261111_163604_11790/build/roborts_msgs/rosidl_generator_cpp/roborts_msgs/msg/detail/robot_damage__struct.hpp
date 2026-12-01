// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/RobotDamage.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__RobotDamage __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__RobotDamage __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct RobotDamage_
{
  using Type = RobotDamage_<ContainerAllocator>;

  explicit RobotDamage_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->damage_type = 0;
      this->damage_source = 0;
    }
  }

  explicit RobotDamage_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->damage_type = 0;
      this->damage_source = 0;
    }
  }

  // field types and members
  using _damage_type_type =
    uint8_t;
  _damage_type_type damage_type;
  using _damage_source_type =
    uint8_t;
  _damage_source_type damage_source;

  // setters for named parameter idiom
  Type & set__damage_type(
    const uint8_t & _arg)
  {
    this->damage_type = _arg;
    return *this;
  }
  Type & set__damage_source(
    const uint8_t & _arg)
  {
    this->damage_source = _arg;
    return *this;
  }

  // constant declarations
  static constexpr uint8_t ARMOR =
    0u;
  static constexpr uint8_t OFFLINE =
    1u;
  static constexpr uint8_t EXCEED_SHOOT_SPEED =
    2u;
  static constexpr uint8_t EXCEED_SHOOT_HEAT =
    3u;
  static constexpr uint8_t EXCEED_CHASSIS_POWER =
    4u;
  static constexpr uint8_t OBSTACLE_COLLISION =
    5u;
  static constexpr uint8_t FORWARD =
    0u;
  static constexpr uint8_t LEFT =
    1u;
  static constexpr uint8_t BACKWARD =
    2u;
  static constexpr uint8_t RIGHT =
    3u;

  // pointer types
  using RawPtr =
    roborts_msgs::msg::RobotDamage_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::RobotDamage_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotDamage_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::RobotDamage_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__RobotDamage
    std::shared_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__RobotDamage
    std::shared_ptr<roborts_msgs::msg::RobotDamage_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const RobotDamage_ & other) const
  {
    if (this->damage_type != other.damage_type) {
      return false;
    }
    if (this->damage_source != other.damage_source) {
      return false;
    }
    return true;
  }
  bool operator!=(const RobotDamage_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct RobotDamage_

// alias to use template instance with default allocator
using RobotDamage =
  roborts_msgs::msg::RobotDamage_<std::allocator<void>>;

// constant definitions
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::ARMOR;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::OFFLINE;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::EXCEED_SHOOT_SPEED;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::EXCEED_SHOOT_HEAT;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::EXCEED_CHASSIS_POWER;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::OBSTACLE_COLLISION;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::FORWARD;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::LEFT;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::BACKWARD;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t RobotDamage_<ContainerAllocator>::RIGHT;
#endif  // __cplusplus < 201703L

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__ROBOT_DAMAGE__STRUCT_HPP_
