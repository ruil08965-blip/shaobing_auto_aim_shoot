// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:srv/ShootCmd.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__STRUCT_HPP_
#define ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__srv__ShootCmd_Request __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__srv__ShootCmd_Request __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct ShootCmd_Request_
{
  using Type = ShootCmd_Request_<ContainerAllocator>;

  explicit ShootCmd_Request_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->mode = 0;
      this->number = 0;
    }
  }

  explicit ShootCmd_Request_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->mode = 0;
      this->number = 0;
    }
  }

  // field types and members
  using _mode_type =
    uint8_t;
  _mode_type mode;
  using _number_type =
    uint8_t;
  _number_type number;

  // setters for named parameter idiom
  Type & set__mode(
    const uint8_t & _arg)
  {
    this->mode = _arg;
    return *this;
  }
  Type & set__number(
    const uint8_t & _arg)
  {
    this->number = _arg;
    return *this;
  }

  // constant declarations
  static constexpr uint8_t STOP =
    0u;
  static constexpr uint8_t ONCE =
    1u;
  static constexpr uint8_t CONTINUOUS =
    2u;

  // pointer types
  using RawPtr =
    roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__srv__ShootCmd_Request
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__srv__ShootCmd_Request
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Request_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const ShootCmd_Request_ & other) const
  {
    if (this->mode != other.mode) {
      return false;
    }
    if (this->number != other.number) {
      return false;
    }
    return true;
  }
  bool operator!=(const ShootCmd_Request_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct ShootCmd_Request_

// alias to use template instance with default allocator
using ShootCmd_Request =
  roborts_msgs::srv::ShootCmd_Request_<std::allocator<void>>;

// constant definitions
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t ShootCmd_Request_<ContainerAllocator>::STOP;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t ShootCmd_Request_<ContainerAllocator>::ONCE;
#endif  // __cplusplus < 201703L
#if __cplusplus < 201703L
// static constexpr member variable definitions are only needed in C++14 and below, deprecated in C++17
template<typename ContainerAllocator>
constexpr uint8_t ShootCmd_Request_<ContainerAllocator>::CONTINUOUS;
#endif  // __cplusplus < 201703L

}  // namespace srv

}  // namespace roborts_msgs


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__srv__ShootCmd_Response __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__srv__ShootCmd_Response __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct ShootCmd_Response_
{
  using Type = ShootCmd_Response_<ContainerAllocator>;

  explicit ShootCmd_Response_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->received = false;
    }
  }

  explicit ShootCmd_Response_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->received = false;
    }
  }

  // field types and members
  using _received_type =
    bool;
  _received_type received;

  // setters for named parameter idiom
  Type & set__received(
    const bool & _arg)
  {
    this->received = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__srv__ShootCmd_Response
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__srv__ShootCmd_Response
    std::shared_ptr<roborts_msgs::srv::ShootCmd_Response_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const ShootCmd_Response_ & other) const
  {
    if (this->received != other.received) {
      return false;
    }
    return true;
  }
  bool operator!=(const ShootCmd_Response_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct ShootCmd_Response_

// alias to use template instance with default allocator
using ShootCmd_Response =
  roborts_msgs::srv::ShootCmd_Response_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace roborts_msgs

namespace roborts_msgs
{

namespace srv
{

struct ShootCmd
{
  using Request = roborts_msgs::srv::ShootCmd_Request;
  using Response = roborts_msgs::srv::ShootCmd_Response;
};

}  // namespace srv

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__SRV__DETAIL__SHOOT_CMD__STRUCT_HPP_
