// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/GameZone.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__GameZone __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__GameZone __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct GameZone_
{
  using Type = GameZone_<ContainerAllocator>;

  explicit GameZone_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->type = 0;
      this->active = false;
    }
  }

  explicit GameZone_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->type = 0;
      this->active = false;
    }
  }

  // field types and members
  using _type_type =
    uint8_t;
  _type_type type;
  using _active_type =
    bool;
  _active_type active;

  // setters for named parameter idiom
  Type & set__type(
    const uint8_t & _arg)
  {
    this->type = _arg;
    return *this;
  }
  Type & set__active(
    const bool & _arg)
  {
    this->active = _arg;
    return *this;
  }

  // constant declarations
  static constexpr uint8_t RED_HP_RECOVERY =
    1u;
  static constexpr uint8_t RED_BULLET_SUPPLY =
    2u;
  static constexpr uint8_t BLUE_HP_RECOVERY =
    3u;
  static constexpr uint8_t BLUE_BULLET_SUPPLY =
    4u;
  static constexpr uint8_t DISABLE_SHOOTING =
    5u;
  static constexpr uint8_t DISABLE_MOVEMENT =
    6u;

  // pointer types
  using RawPtr =
    roborts_msgs::msg::GameZone_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::GameZone_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameZone_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameZone_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__GameZone
    std::shared_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__GameZone
    std::shared_ptr<roborts_msgs::msg::GameZone_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const GameZone_ & other) const
  {
    if (this->type != other.type) {
      return false;
    }
    if (this->active != other.active) {
      return false;
    }
    return true;
  }
  bool operator!=(const GameZone_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct GameZone_

// alias to use template instance with default allocator
using GameZone =
  roborts_msgs::msg::GameZone_<std::allocator<void>>;

// constant definitions
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameZone_<ContainerAllocator>::RED_HP_RECOVERY;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameZone_<ContainerAllocator>::RED_BULLET_SUPPLY;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameZone_<ContainerAllocator>::BLUE_HP_RECOVERY;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameZone_<ContainerAllocator>::BLUE_BULLET_SUPPLY;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameZone_<ContainerAllocator>::DISABLE_SHOOTING;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameZone_<ContainerAllocator>::DISABLE_MOVEMENT;
#endif  // __cplusplus < 201703L

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE__STRUCT_HPP_
