// generated from rosidl_typesupport_fastrtps_c/resource/idl__type_support_c.cpp.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/robot_sentry_status__rosidl_typesupport_fastrtps_c.h"


#include <cassert>
#include <limits>
#include <string>
#include "rosidl_typesupport_fastrtps_c/identifier.h"
#include "rosidl_typesupport_fastrtps_c/wstring_conversion.hpp"
#include "rosidl_typesupport_fastrtps_cpp/message_type_support.h"
#include "roborts_msgs/msg/rosidl_typesupport_fastrtps_c__visibility_control.h"
#include "roborts_msgs/msg/detail/robot_sentry_status__struct.h"
#include "roborts_msgs/msg/detail/robot_sentry_status__functions.h"
#include "fastcdr/Cdr.h"

#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wunused-parameter"
# ifdef __clang__
#  pragma clang diagnostic ignored "-Wdeprecated-register"
#  pragma clang diagnostic ignored "-Wreturn-type-c-linkage"
# endif
#endif
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif

// includes and forward declarations of message dependencies and their conversion functions

#if defined(__cplusplus)
extern "C"
{
#endif


// forward declare type support functions


using _RobotSentryStatus__ros_msg_type = roborts_msgs__msg__RobotSentryStatus;

static bool _RobotSentryStatus__cdr_serialize(
  const void * untyped_ros_message,
  eprosima::fastcdr::Cdr & cdr)
{
  if (!untyped_ros_message) {
    fprintf(stderr, "ros message handle is null\n");
    return false;
  }
  const _RobotSentryStatus__ros_msg_type * ros_message = static_cast<const _RobotSentryStatus__ros_msg_type *>(untyped_ros_message);
  // Field name: allowed_fire_count
  {
    cdr << ros_message->allowed_fire_count;
  }

  // Field name: remote_fire_exchange_count
  {
    cdr << ros_message->remote_fire_exchange_count;
  }

  // Field name: remote_health_exchange_count
  {
    cdr << ros_message->remote_health_exchange_count;
  }

  // Field name: can_confirm_free_revive
  {
    cdr << (ros_message->can_confirm_free_revive ? true : false);
  }

  // Field name: can_exchange_immediate_revive
  {
    cdr << (ros_message->can_exchange_immediate_revive ? true : false);
  }

  // Field name: immediate_revive_cost
  {
    cdr << ros_message->immediate_revive_cost;
  }

  // Field name: reserved
  {
    cdr << ros_message->reserved;
  }

  // Field name: is_out_of_combat
  {
    cdr << (ros_message->is_out_of_combat ? true : false);
  }

  // Field name: team_17mm_fire_remaining
  {
    cdr << ros_message->team_17mm_fire_remaining;
  }

  // Field name: reserved_1
  {
    cdr << ros_message->reserved_1;
  }

  return true;
}

static bool _RobotSentryStatus__cdr_deserialize(
  eprosima::fastcdr::Cdr & cdr,
  void * untyped_ros_message)
{
  if (!untyped_ros_message) {
    fprintf(stderr, "ros message handle is null\n");
    return false;
  }
  _RobotSentryStatus__ros_msg_type * ros_message = static_cast<_RobotSentryStatus__ros_msg_type *>(untyped_ros_message);
  // Field name: allowed_fire_count
  {
    cdr >> ros_message->allowed_fire_count;
  }

  // Field name: remote_fire_exchange_count
  {
    cdr >> ros_message->remote_fire_exchange_count;
  }

  // Field name: remote_health_exchange_count
  {
    cdr >> ros_message->remote_health_exchange_count;
  }

  // Field name: can_confirm_free_revive
  {
    uint8_t tmp;
    cdr >> tmp;
    ros_message->can_confirm_free_revive = tmp ? true : false;
  }

  // Field name: can_exchange_immediate_revive
  {
    uint8_t tmp;
    cdr >> tmp;
    ros_message->can_exchange_immediate_revive = tmp ? true : false;
  }

  // Field name: immediate_revive_cost
  {
    cdr >> ros_message->immediate_revive_cost;
  }

  // Field name: reserved
  {
    cdr >> ros_message->reserved;
  }

  // Field name: is_out_of_combat
  {
    uint8_t tmp;
    cdr >> tmp;
    ros_message->is_out_of_combat = tmp ? true : false;
  }

  // Field name: team_17mm_fire_remaining
  {
    cdr >> ros_message->team_17mm_fire_remaining;
  }

  // Field name: reserved_1
  {
    cdr >> ros_message->reserved_1;
  }

  return true;
}  // NOLINT(readability/fn_size)

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_roborts_msgs
size_t get_serialized_size_roborts_msgs__msg__RobotSentryStatus(
  const void * untyped_ros_message,
  size_t current_alignment)
{
  const _RobotSentryStatus__ros_msg_type * ros_message = static_cast<const _RobotSentryStatus__ros_msg_type *>(untyped_ros_message);
  (void)ros_message;
  size_t initial_alignment = current_alignment;

  const size_t padding = 4;
  const size_t wchar_size = 4;
  (void)padding;
  (void)wchar_size;

  // field.name allowed_fire_count
  {
    size_t item_size = sizeof(ros_message->allowed_fire_count);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name remote_fire_exchange_count
  {
    size_t item_size = sizeof(ros_message->remote_fire_exchange_count);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name remote_health_exchange_count
  {
    size_t item_size = sizeof(ros_message->remote_health_exchange_count);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name can_confirm_free_revive
  {
    size_t item_size = sizeof(ros_message->can_confirm_free_revive);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name can_exchange_immediate_revive
  {
    size_t item_size = sizeof(ros_message->can_exchange_immediate_revive);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name immediate_revive_cost
  {
    size_t item_size = sizeof(ros_message->immediate_revive_cost);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name reserved
  {
    size_t item_size = sizeof(ros_message->reserved);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name is_out_of_combat
  {
    size_t item_size = sizeof(ros_message->is_out_of_combat);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name team_17mm_fire_remaining
  {
    size_t item_size = sizeof(ros_message->team_17mm_fire_remaining);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }
  // field.name reserved_1
  {
    size_t item_size = sizeof(ros_message->reserved_1);
    current_alignment += item_size +
      eprosima::fastcdr::Cdr::alignment(current_alignment, item_size);
  }

  return current_alignment - initial_alignment;
}

static uint32_t _RobotSentryStatus__get_serialized_size(const void * untyped_ros_message)
{
  return static_cast<uint32_t>(
    get_serialized_size_roborts_msgs__msg__RobotSentryStatus(
      untyped_ros_message, 0));
}

ROSIDL_TYPESUPPORT_FASTRTPS_C_PUBLIC_roborts_msgs
size_t max_serialized_size_roborts_msgs__msg__RobotSentryStatus(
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

  // member: allowed_fire_count
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint32_t);
    current_alignment += array_size * sizeof(uint32_t) +
      eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(uint32_t));
  }
  // member: remote_fire_exchange_count
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }
  // member: remote_health_exchange_count
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }
  // member: can_confirm_free_revive
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }
  // member: can_exchange_immediate_revive
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }
  // member: immediate_revive_cost
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint16_t);
    current_alignment += array_size * sizeof(uint16_t) +
      eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(uint16_t));
  }
  // member: reserved
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }
  // member: is_out_of_combat
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }
  // member: team_17mm_fire_remaining
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint16_t);
    current_alignment += array_size * sizeof(uint16_t) +
      eprosima::fastcdr::Cdr::alignment(current_alignment, sizeof(uint16_t));
  }
  // member: reserved_1
  {
    size_t array_size = 1;

    last_member_size = array_size * sizeof(uint8_t);
    current_alignment += array_size * sizeof(uint8_t);
  }

  size_t ret_val = current_alignment - initial_alignment;
  if (is_plain) {
    // All members are plain, and type is not empty.
    // We still need to check that the in-memory alignment
    // is the same as the CDR mandated alignment.
    using DataType = roborts_msgs__msg__RobotSentryStatus;
    is_plain =
      (
      offsetof(DataType, reserved_1) +
      last_member_size
      ) == ret_val;
  }

  return ret_val;
}

static size_t _RobotSentryStatus__max_serialized_size(char & bounds_info)
{
  bool full_bounded;
  bool is_plain;
  size_t ret_val;

  ret_val = max_serialized_size_roborts_msgs__msg__RobotSentryStatus(
    full_bounded, is_plain, 0);

  bounds_info =
    is_plain ? ROSIDL_TYPESUPPORT_FASTRTPS_PLAIN_TYPE :
    full_bounded ? ROSIDL_TYPESUPPORT_FASTRTPS_BOUNDED_TYPE : ROSIDL_TYPESUPPORT_FASTRTPS_UNBOUNDED_TYPE;
  return ret_val;
}


static message_type_support_callbacks_t __callbacks_RobotSentryStatus = {
  "roborts_msgs::msg",
  "RobotSentryStatus",
  _RobotSentryStatus__cdr_serialize,
  _RobotSentryStatus__cdr_deserialize,
  _RobotSentryStatus__get_serialized_size,
  _RobotSentryStatus__max_serialized_size
};

static rosidl_message_type_support_t _RobotSentryStatus__type_support = {
  rosidl_typesupport_fastrtps_c__identifier,
  &__callbacks_RobotSentryStatus,
  get_message_typesupport_handle_function,
};

const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_c, roborts_msgs, msg, RobotSentryStatus)() {
  return &_RobotSentryStatus__type_support;
}

#if defined(__cplusplus)
}
#endif
