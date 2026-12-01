// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/robot_sentry_status__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


bool
roborts_msgs__msg__RobotSentryStatus__init(roborts_msgs__msg__RobotSentryStatus * msg)
{
  if (!msg) {
    return false;
  }
  // allowed_fire_count
  // remote_fire_exchange_count
  // remote_health_exchange_count
  // can_confirm_free_revive
  // can_exchange_immediate_revive
  // immediate_revive_cost
  // reserved
  // is_out_of_combat
  // team_17mm_fire_remaining
  // reserved_1
  return true;
}

void
roborts_msgs__msg__RobotSentryStatus__fini(roborts_msgs__msg__RobotSentryStatus * msg)
{
  if (!msg) {
    return;
  }
  // allowed_fire_count
  // remote_fire_exchange_count
  // remote_health_exchange_count
  // can_confirm_free_revive
  // can_exchange_immediate_revive
  // immediate_revive_cost
  // reserved
  // is_out_of_combat
  // team_17mm_fire_remaining
  // reserved_1
}

bool
roborts_msgs__msg__RobotSentryStatus__are_equal(const roborts_msgs__msg__RobotSentryStatus * lhs, const roborts_msgs__msg__RobotSentryStatus * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // allowed_fire_count
  if (lhs->allowed_fire_count != rhs->allowed_fire_count) {
    return false;
  }
  // remote_fire_exchange_count
  if (lhs->remote_fire_exchange_count != rhs->remote_fire_exchange_count) {
    return false;
  }
  // remote_health_exchange_count
  if (lhs->remote_health_exchange_count != rhs->remote_health_exchange_count) {
    return false;
  }
  // can_confirm_free_revive
  if (lhs->can_confirm_free_revive != rhs->can_confirm_free_revive) {
    return false;
  }
  // can_exchange_immediate_revive
  if (lhs->can_exchange_immediate_revive != rhs->can_exchange_immediate_revive) {
    return false;
  }
  // immediate_revive_cost
  if (lhs->immediate_revive_cost != rhs->immediate_revive_cost) {
    return false;
  }
  // reserved
  if (lhs->reserved != rhs->reserved) {
    return false;
  }
  // is_out_of_combat
  if (lhs->is_out_of_combat != rhs->is_out_of_combat) {
    return false;
  }
  // team_17mm_fire_remaining
  if (lhs->team_17mm_fire_remaining != rhs->team_17mm_fire_remaining) {
    return false;
  }
  // reserved_1
  if (lhs->reserved_1 != rhs->reserved_1) {
    return false;
  }
  return true;
}

bool
roborts_msgs__msg__RobotSentryStatus__copy(
  const roborts_msgs__msg__RobotSentryStatus * input,
  roborts_msgs__msg__RobotSentryStatus * output)
{
  if (!input || !output) {
    return false;
  }
  // allowed_fire_count
  output->allowed_fire_count = input->allowed_fire_count;
  // remote_fire_exchange_count
  output->remote_fire_exchange_count = input->remote_fire_exchange_count;
  // remote_health_exchange_count
  output->remote_health_exchange_count = input->remote_health_exchange_count;
  // can_confirm_free_revive
  output->can_confirm_free_revive = input->can_confirm_free_revive;
  // can_exchange_immediate_revive
  output->can_exchange_immediate_revive = input->can_exchange_immediate_revive;
  // immediate_revive_cost
  output->immediate_revive_cost = input->immediate_revive_cost;
  // reserved
  output->reserved = input->reserved;
  // is_out_of_combat
  output->is_out_of_combat = input->is_out_of_combat;
  // team_17mm_fire_remaining
  output->team_17mm_fire_remaining = input->team_17mm_fire_remaining;
  // reserved_1
  output->reserved_1 = input->reserved_1;
  return true;
}

roborts_msgs__msg__RobotSentryStatus *
roborts_msgs__msg__RobotSentryStatus__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__RobotSentryStatus * msg = (roborts_msgs__msg__RobotSentryStatus *)allocator.allocate(sizeof(roborts_msgs__msg__RobotSentryStatus), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(roborts_msgs__msg__RobotSentryStatus));
  bool success = roborts_msgs__msg__RobotSentryStatus__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
roborts_msgs__msg__RobotSentryStatus__destroy(roborts_msgs__msg__RobotSentryStatus * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    roborts_msgs__msg__RobotSentryStatus__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
roborts_msgs__msg__RobotSentryStatus__Sequence__init(roborts_msgs__msg__RobotSentryStatus__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__RobotSentryStatus * data = NULL;

  if (size) {
    data = (roborts_msgs__msg__RobotSentryStatus *)allocator.zero_allocate(size, sizeof(roborts_msgs__msg__RobotSentryStatus), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = roborts_msgs__msg__RobotSentryStatus__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        roborts_msgs__msg__RobotSentryStatus__fini(&data[i - 1]);
      }
      allocator.deallocate(data, allocator.state);
      return false;
    }
  }
  array->data = data;
  array->size = size;
  array->capacity = size;
  return true;
}

void
roborts_msgs__msg__RobotSentryStatus__Sequence__fini(roborts_msgs__msg__RobotSentryStatus__Sequence * array)
{
  if (!array) {
    return;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();

  if (array->data) {
    // ensure that data and capacity values are consistent
    assert(array->capacity > 0);
    // finalize all array elements
    for (size_t i = 0; i < array->capacity; ++i) {
      roborts_msgs__msg__RobotSentryStatus__fini(&array->data[i]);
    }
    allocator.deallocate(array->data, allocator.state);
    array->data = NULL;
    array->size = 0;
    array->capacity = 0;
  } else {
    // ensure that data, size, and capacity values are consistent
    assert(0 == array->size);
    assert(0 == array->capacity);
  }
}

roborts_msgs__msg__RobotSentryStatus__Sequence *
roborts_msgs__msg__RobotSentryStatus__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__RobotSentryStatus__Sequence * array = (roborts_msgs__msg__RobotSentryStatus__Sequence *)allocator.allocate(sizeof(roborts_msgs__msg__RobotSentryStatus__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = roborts_msgs__msg__RobotSentryStatus__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
roborts_msgs__msg__RobotSentryStatus__Sequence__destroy(roborts_msgs__msg__RobotSentryStatus__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    roborts_msgs__msg__RobotSentryStatus__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
roborts_msgs__msg__RobotSentryStatus__Sequence__are_equal(const roborts_msgs__msg__RobotSentryStatus__Sequence * lhs, const roborts_msgs__msg__RobotSentryStatus__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!roborts_msgs__msg__RobotSentryStatus__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
roborts_msgs__msg__RobotSentryStatus__Sequence__copy(
  const roborts_msgs__msg__RobotSentryStatus__Sequence * input,
  roborts_msgs__msg__RobotSentryStatus__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(roborts_msgs__msg__RobotSentryStatus);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    roborts_msgs__msg__RobotSentryStatus * data =
      (roborts_msgs__msg__RobotSentryStatus *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!roborts_msgs__msg__RobotSentryStatus__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          roborts_msgs__msg__RobotSentryStatus__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!roborts_msgs__msg__RobotSentryStatus__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
