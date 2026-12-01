// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/GameStatus.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__GameStatus __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__GameStatus __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct GameStatus_
{
  using Type = GameStatus_<ContainerAllocator>;

  explicit GameStatus_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->game_status = 0;
      this->remaining_time = 0;
    }
  }

  explicit GameStatus_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->game_status = 0;
      this->remaining_time = 0;
    }
  }

  // field types and members
  using _game_status_type =
    uint8_t;
  _game_status_type game_status;
  using _remaining_time_type =
    uint16_t;
  _remaining_time_type remaining_time;

  // setters for named parameter idiom
  Type & set__game_status(
    const uint8_t & _arg)
  {
    this->game_status = _arg;
    return *this;
  }
  Type & set__remaining_time(
    const uint16_t & _arg)
  {
    this->remaining_time = _arg;
    return *this;
  }

  // constant declarations
  static constexpr uint8_t READY =
    0u;
  static constexpr uint8_t PREPARATION =
    1u;
  static constexpr uint8_t INITIALIZE =
    2u;
  static constexpr uint8_t FIVE_SEC_CD =
    3u;
  static constexpr uint8_t GAME =
    4u;
  static constexpr uint8_t END =
    5u;

  // pointer types
  using RawPtr =
    roborts_msgs::msg::GameStatus_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::GameStatus_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameStatus_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameStatus_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__GameStatus
    std::shared_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__GameStatus
    std::shared_ptr<roborts_msgs::msg::GameStatus_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const GameStatus_ & other) const
  {
    if (this->game_status != other.game_status) {
      return false;
    }
    if (this->remaining_time != other.remaining_time) {
      return false;
    }
    return true;
  }
  bool operator!=(const GameStatus_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct GameStatus_

// alias to use template instance with default allocator
using GameStatus =
  roborts_msgs::msg::GameStatus_<std::allocator<void>>;

// constant definitions
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameStatus_<ContainerAllocator>::READY;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameStatus_<ContainerAllocator>::PREPARATION;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameStatus_<ContainerAllocator>::INITIALIZE;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameStatus_<ContainerAllocator>::FIVE_SEC_CD;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameStatus_<ContainerAllocator>::GAME;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t GameStatus_<ContainerAllocator>::END;
#endif  // __cplusplus < 201703L

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_STATUS__STRUCT_HPP_
