// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:srv/FricWhl.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__STRUCT_HPP_
#define ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__srv__FricWhl_Request __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__srv__FricWhl_Request __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct FricWhl_Request_
{
  using Type = FricWhl_Request_<ContainerAllocator>;

  explicit FricWhl_Request_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->open = false;
    }
  }

  explicit FricWhl_Request_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    (void)_alloc;
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->open = false;
    }
  }

  // field types and members
  using _open_type =
    bool;
  _open_type open;

  // setters for named parameter idiom
  Type & set__open(
    const bool & _arg)
  {
    this->open = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::srv::FricWhl_Request_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::srv::FricWhl_Request_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::FricWhl_Request_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::FricWhl_Request_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__srv__FricWhl_Request
    std::shared_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__srv__FricWhl_Request
    std::shared_ptr<roborts_msgs::srv::FricWhl_Request_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const FricWhl_Request_ & other) const
  {
    if (this->open != other.open) {
      return false;
    }
    return true;
  }
  bool operator!=(const FricWhl_Request_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct FricWhl_Request_

// alias to use template instance with default allocator
using FricWhl_Request =
  roborts_msgs::srv::FricWhl_Request_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace roborts_msgs


#ifndef _WIN32
# define DEPRECATED__roborts_msgs__srv__FricWhl_Response __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__srv__FricWhl_Response __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace srv
{

// message struct
template<class ContainerAllocator>
struct FricWhl_Response_
{
  using Type = FricWhl_Response_<ContainerAllocator>;

  explicit FricWhl_Response_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->received = false;
    }
  }

  explicit FricWhl_Response_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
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
    roborts_msgs::srv::FricWhl_Response_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::srv::FricWhl_Response_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::FricWhl_Response_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::srv::FricWhl_Response_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__srv__FricWhl_Response
    std::shared_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__srv__FricWhl_Response
    std::shared_ptr<roborts_msgs::srv::FricWhl_Response_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const FricWhl_Response_ & other) const
  {
    if (this->received != other.received) {
      return false;
    }
    return true;
  }
  bool operator!=(const FricWhl_Response_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct FricWhl_Response_

// alias to use template instance with default allocator
using FricWhl_Response =
  roborts_msgs::srv::FricWhl_Response_<std::allocator<void>>;

// constant definitions

}  // namespace srv

}  // namespace roborts_msgs

namespace roborts_msgs
{

namespace srv
{

struct FricWhl
{
  using Request = roborts_msgs::srv::FricWhl_Request;
  using Response = roborts_msgs::srv::FricWhl_Response;
};

}  // namespace srv

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__SRV__DETAIL__FRIC_WHL__STRUCT_HPP_
