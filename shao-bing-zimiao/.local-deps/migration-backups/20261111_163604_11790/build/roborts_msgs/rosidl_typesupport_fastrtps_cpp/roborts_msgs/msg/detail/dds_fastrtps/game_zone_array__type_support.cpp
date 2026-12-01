// generated from rosidl_typesupport_fastrtps_cpp/resource/idl__type_support.cpp.em
// with input from roborts_msgs:msg/GameZoneArray.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/game_zone_array__rosidl_typesupport_fastrtps_cpp.hpp"
#include "roborts_msgs/msg/detail/game_zone_array__struct.hpp"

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
bool cdr_serialize(
  const roborts_msgs::msg::GameZone &,
  eprosima::fastcdr::Cdr &);
bool cdr_deserialize(
  eprosima::fastcdr::Cdr &,
  roborts_msgs::msg::GameZone &);
size_t get_serialized_size(
  const roborts_msgs::msg::GameZone &,
  size_t current_alignment);
size_t
max_serialized_size_GameZone(
  bool & full_bounded,
  bool & is_plain,
  size_t current_alignment);
}  // namespace typesupport_fastrtps_cpp
}  // namespace msg
}  // namespace roborts_msgs


namespace roborts_msgs
{

namespace msg
{

namespace typesupport_fastrtps_cpp
{

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
cdr_serialize(
  const roborts_msgs::msg::GameZoneArray & ros_message,
  eprosima::fastcdr::Cdr & cdr)
{
  // Member: zone
  {
    for (size_t i = 0; i < 6; i++) {
      roborts_msgs::msg::typesupport_fastrtps_cpp::cdr_serialize(
        ros_message.zone[i],
        cdr);
    }
  }
  return true;
}

bool
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  roborts_msgs::msg::GameZoneArray & ros_message)
{
  // Member: zone
  {
    for (size_t i = 0; i < 6; i++) {
      roborts_msgs::msg::typesupport_fastrtps_cpp::cdr_deserialize(
        cdr,
        ros_message.zone[i]);
    }
  }

  return true;
}  // NOLINT(readability/fn_size)

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
get_serialized_size(
  const roborts_msgs::msg::GameZoneArray & ros_message,
  size_t current_alignment)
{
  size_t initial_alignment = current_alignment;

  const size_t padding = 4;
  const size_t wchar_size = 4;
  (void)padding;
  (void)wchar_size;

  // Member: zone
  {
    size_t array_size = 6;

    for (size_t index = 0; index < array_size; ++index) {
      current_alignment +=
        roborts_msgs::msg::typesupport_fastrtps_cpp::get_serialized_size(
        ros_message.zone[index], current_alignment);
    }
  }

  return current_alignment - initial_alignment;
}

size_t
ROSIDL_TYPESUPPORT_FASTRTPS_CPP_PUBLIC_roborts_msgs
max_serialized_size_GameZoneArray(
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


  // Member: zone
  {
    size_t array_size = 6;


    last_member_size = 0;
    for (size_t index = 0; index < array_size; ++index) {
      bool inner_full_bounded;
      bool inner_is_plain;
      size_t inner_size =
        roborts_msgs::msg::typesupport_fastrtps_cpp::max_serialized_size_GameZone(
        inner_full_bounded, inner_is_plain, current_alignment);
      last_member_size += inner_size;
      current_alignment += inner_size;
      full_bounded &= inner_full_bounded;
      is_plain &= inner_is_plain;
    }
  }

  size_t ret_val = current_alignment - initial_alignment;
  if (is_plain) {
    // All members are plain, and type is not empty.
    // We still need to check that the in-memory alignment
    // is the same as the CDR mandated alignment.
    using DataType = roborts_msgs::msg::GameZoneArray;
    is_plain =
      (
      offsetof(DataType, zone) +
      last_member_size
      ) == ret_val;
  }

  return ret_val;
}

static bool _GameZoneArray__cdr_serialize(
  const void * untyped_ros_message,
  eprosima::fastcdr::Cdr & cdr)
{
  auto typed_message =
    static_cast<const roborts_msgs::msg::GameZoneArray *>(
    untyped_ros_message);
  return cdr_serialize(*typed_message, cdr);
}

static bool _GameZoneArray__cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  void * untyped_ros_message)
{
  auto typed_message =
    static_cast<roborts_msgs::msg::GameZoneArray *>(
    untyped_ros_message);
  return cdr_deserialize(cdr, *typed_message);
}

static uint32_t _GameZoneArray__get_serialized_size(
  const void * untyped_ros_message)
{
  auto typed_message =
    static_cast<const roborts_msgs::msg::GameZoneArray *>(
    untyped_ros_message);
  return static_cast<uint32_t>(get_serialized_size(*typed_message, 0));
}

static size_t _GameZoneArray__max_serialized_size(char & bounds_info)
{
  bool full_bounded;
  bool is_plain;
  size_t ret_val;

  ret_val = max_serialized_size_GameZoneArray(full_bounded, is_plain, 0);

  bounds_info =
    is_plain ? ROSIDL_TYPESUPPORT_FASTRTPS_PLAIN_TYPE :
    full_bounded ? ROSIDL_TYPESUPPORT_FASTRTPS_BOUNDED_TYPE : ROSIDL_TYPESUPPORT_FASTRTPS_UNBOUNDED_TYPE;
  return ret_val;
}

static message_type_support_callbacks_t _GameZoneArray__callbacks = {
  "roborts_msgs::msg",
  "GameZoneArray",
  _GameZoneArray__cdr_serialize,
  _GameZoneArray__cdr_deserialize,
  _GameZoneArray__get_serialized_size,
  _GameZoneArray__max_serialized_size
};

static rosidl_message_type_support_t _GameZoneArray__handle = {
  rosidl_typesupport_fastrtps_cpp::typesupport_identifier,
  &_GameZoneArray__callbacks,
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
get_message_type_support_handle<roborts_msgs::msg::GameZoneArray>()
{
  return &roborts_msgs::msg::typesupport_fastrtps_cpp::_GameZoneArray__handle;
}

}  // namespace rosidl_typesupport_fastrtps_cpp

#ifdef __cplusplus
extern "C"
{
#endif

const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, roborts_msgs, msg, GameZoneArray)() {
  return &roborts_msgs::msg::typesupport_fastrtps_cpp::_GameZoneArray__handle;
}

#ifdef __cplusplus
}
#endif
