// generated from rosidl_typesupport_fastrtps_cpp/resource/idl__type_support.cpp.em
// with input from roborts_msgs:msg/AimingPoint.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/aiming_point__rosidl_typesupport_fastrtps_cpp.hpp"
#include "roborts_msgs/msg/detail/aiming_point__struct.hpp"

#include <limits>
#include <stdexcept>
#include <string>
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_fastrtps_cpp/identifier.hpp"
#include "rosidl_typesupport_fastrtps_cpp/message_type_support.h"
#include "rosidl_typesupport_fastrtps_cpp/message_type_support_decl.hpp"
#include "rosidl_typesupport_fastrtps_cpp/wstring_conversion.hpp"
#include "fastcdr/Cdr.h"


// forward declaration of message dependencies and their conversion functions

namespace roborts_msgs
{

namespace msg
{

namespace typesupport_fastrtps_cpp
{

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
cdr_serialize(
  const roborts_msgs::msg::AimingPoint & ros_message,
  eprosima::fastcdr::Cdr & cdr)
{
  // Member: aim_x
  cdr << ros_message.aim_x;
  // Member: aim_y
  cdr << ros_message.aim_y;
  // Member: aim_z
  cdr << ros_message.aim_z;
  return true;
}

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  roborts_msgs::msg::AimingPoint & ros_message)
{
  // Member: aim_x
  cdr >> ros_message.aim_x;

  // Member: aim_y
  cdr >> ros_message.aim_y;

  // Member: aim_z
  cdr >> ros_message.aim_z;

  return true;
}  // NOLINT(readability/fn_size)

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
get_serialized_size(
  const roborts_msgs::msg::AimingPoint & ros_message,
  size_t current_alignment)
{
  size_t initial_alignment = current_alignment;

  const size_t padding = 4;
  const size_t wchar_size = 4;
  (void)padding;
  (void)wchar_size;

  // Member: aim_x
  {
    size_t item_size = sizeof(ros_message.aim_x);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // Member: aim_y
  {
    size_t item_size = sizeof(ros_message.aim_y);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // Member: aim_z
  {
    size_t item_size = sizeof(ros_message.aim_z);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }

  return current_alignment - initial_alignment;
}

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
max_serialized_size_AimingPoint(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment)
{
  size_t initial_alignment = current_alignment;

  const size_t padding = 4;
  const size_t wchar_size = 4;
  size_t last_member_size = 0;
  (void)last_member_size;
  (void)padding;
  (void)wchar_size;

  full_bounded = true;
  is_plain = true;


  // Member: aim_x
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint64_t);
    current_alignment += array_size * sizeof(uint64_t) +
      eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(uint64_t));
  }

  // Member: aim_y
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint64_t);
    current_alignment += array_size * sizeof(uint64_t) +
      eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(uint64_t));
  }

  // Member: aim_z
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint64_t);
    current_alignment += array_size * sizeof(uint64_t) +
      eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(uint64_t));
  }

  size_t ret_val = current_alignment - initial_alignment;
  if (is_plain) {
    // All members are plain, and type is not empty.
    // We still need to check that the in-memory alignment
    // is the same as the CDR mandated alignment.
    using DataType = roborts_msgs::msg::AimingPoint;
    is_plain =
      (
      offsetof(DataType, aim_z) +
      last_member_size
      ) == ret_val;
  }

  return ret_val;
}

static bool _AimingPoint__cdr_serialize(
  const void * untyped_ros_message,
  eprosima::fastcdr::Cdr & cdr)
{
  auto typed_message =
    static_cast<const roborts_msgs::msg::AimingPoint *>(
    untyped_ros_message);
  return cdr_serialize(*typed_message, cdr);
}

static bool _AimingPoint__cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  void * untyped_ros_message)
{
  auto typed_message =
    static_cast<roborts_msgs::msg::AimingPoint *>(
    untyped_ros_message);
  return cdr_deserialize(cdr, *typed_message);
}

static uint32_t _AimingPoint__get_serialized_size(
  const void * untyped_ros_message)
{
  auto typed_message =
    static_cast<const roborts_msgs::msg::AimingPoint *>(
    untyped_ros_message);
  return static_cast<uint32_t>(get_serialized_size(*typed_message, 0));
}

static size_t _AimingPoint__max_serialized_size(char & bounds_info)
{
  bool full_bounded;
  bool is_plain;
  size_t ret_val;

  ret_val = max_serialized_size_AimingPoint(full_bounded, is_plain, 0);

  bounds_info =
    is_plain ? ROSIDL_TYPESUPPORT_FASTRTPS_PLAIN_TYPE :
    full_bounded ? ROSIDL_TYPESUPPORT_FASTRTPS_BOUNDED_TYPE : ROSIDL_TYPESUPPORT_FASTRTPS_UNBOUNDED_TYPE;
  return ret_val;
}

static message_type_support_callbacks_t _AimingPoint__callbacks = {
  "roborts_msgs::msg",
  "AimingPoint",
  _AimingPoint__cdr_serialize,
  _AimingPoint__cdr_deserialize,
  _AimingPoint__get_serialized_size,
  _AimingPoint__max_serialized_size
};

static rosidl_message_type_support_t _AimingPoint__handle = {
  rosidl_typesupport_fastrtps_cpp::typesupport_identifier,
  &_AimingPoint__callbacks,
  get_message_typesupport_handle_function,
};

}  // namespace typesupport_fastrtps_cpp

}  // namespace msg

}  // namespace roborts_msgs

namespace rosidl_typesupport_fastrtps_cpp
{

template<>
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_EXPORT_roborts_msgs
const rosidl_message_type_support_t *
get_message_type_support_handle<roborts_msgs::msg::AimingPoint>()
{
  return &roborts_msgs::msg::typesupport_fastrtps_cpp::_AimingPoint__handle;
}

}  // namespace rosidl_typesupport_fastrtps_cpp

#ifdef __cplusplus
extern "C"
{
#endif

const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, roborts_msgs, msg, AimingPoint)() {
  return &roborts_msgs::msg::typesupport_fastrtps_cpp::_AimingPoint__handle;
}

#ifdef __cplusplus
}
#endif
