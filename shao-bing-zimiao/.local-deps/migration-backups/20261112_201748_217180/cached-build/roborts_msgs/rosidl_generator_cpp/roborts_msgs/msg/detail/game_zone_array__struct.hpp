// generated from rosidl_generator_cpp/resource/idl__struct.hpp.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice

#ifndef ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__STRUCT_HPP_
#define ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__STRUCT_HPP_

#include <algorithm>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "rosidl_runtime_cpp/bounded_vector.hpp"
#include "rosidl_runtime_cpp/message_initialization.hpp"


// Include directives for member types
// Member 'zone'
#include "roborts_msgs/msg/detail/game_zone__struct.hpp"

#ifndef _WIN32
# define DEPRECATED__roborts_msgs__msg__GameZoneArray __attribute__((deprecated))
#else
# define DEPRECATED__roborts_msgs__msg__GameZoneArray __declspec(deprecated)
#endif

namespace roborts_msgs
{

namespace msg
{

// message struct
template<class ContainerAllocator>
struct GameZoneArray_
{
  using Type = GameZoneArray_<ContainerAllocator>;

  explicit GameZoneArray_(rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->zone.fill(roborts_msgs::msg::GameZone_<ContainerAllocator>{_init});
    }
  }

  explicit GameZoneArray_(const ContainerAllocator & _alloc, rosidl_runtime_cpp::MessageInitialization _init = rosidl_runtime_cpp::MessageInitialization::ALL)
  : zone(_alloc)
  {
    if (rosidl_runtime_cpp::MessageInitialization::ALL == _init ||
      rosidl_runtime_cpp::MessageInitialization::ZERO == _init)
    {
      this->zone.fill(roborts_msgs::msg::GameZone_<ContainerAllocator>{_alloc, _init});
    }
  }

  // field types and members
  using _zone_type =
    std::array<roborts_msgs::msg::GameZone_<ContainerAllocator>, 6>;
  _zone_type zone;

  // setters for named parameter idiom
  Type & set__zone(
    const std::array<roborts_msgs::msg::GameZone_<ContainerAllocator>, 6> & _arg)
  {
    this->zone = _arg;
    return *this;
  }

  // constant declarations

  // pointer types
  using RawPtr =
    roborts_msgs::msg::GameZoneArray_<ContainerAllocator> *;
  using ConstRawPtr =
    const roborts_msgs::msg::GameZoneArray_<ContainerAllocator> *;
  using SharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator>>;
  using ConstSharedPtr =
    std::shared_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator> const>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameZoneArray_<ContainerAllocator>>>
  using UniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator>, Deleter>;

  using UniquePtr = UniquePtrWithDeleter<>;

  template<typename Deleter = std::default_delete<
      roborts_msgs::msg::GameZoneArray_<ContainerAllocator>>>
  using ConstUniquePtrWithDeleter =
    std::unique_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator> const, Deleter>;
  using ConstUniquePtr = ConstUniquePtrWithDeleter<>;

  using WeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator>>;
  using ConstWeakPtr =
    std::weak_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator> const>;

  // pointer types similar to ROS 1, use SharedPtr / ConstSharedPtr instead
  // NOTE: Can't use 'using' here because GNU C++ can't parse attributes properly
  typedef DEPRECATED__roborts_msgs__msg__GameZoneArray
    std::shared_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator>>
    Ptr;
  typedef DEPRECATED__roborts_msgs__msg__GameZoneArray
    std::shared_ptr<roborts_msgs::msg::GameZoneArray_<ContainerAllocator> const>
    ConstPtr;

  // comparison operators
  bool operator==(const GameZoneArray_ & other) const
  {
    if (this->zone != other.zone) {
      return false;
    }
    return true;
  }
  bool operator!=(const GameZoneArray_ & other) const
  {
    return !this->operator==(other);
  }
};  // struct GameZoneArray_

// alias to use template instance with default allocator
using GameZoneArray =
  roborts_msgs::msg::GameZoneArray_<std::allocator<void>>;

// constant definitions

}  // namespace msg

}  // namespace roborts_msgs

#endif  // ROBORTS_MSGS__MSG__DETAIL__GAME_ZONE_ARRAY__STRUCT_HPP_
