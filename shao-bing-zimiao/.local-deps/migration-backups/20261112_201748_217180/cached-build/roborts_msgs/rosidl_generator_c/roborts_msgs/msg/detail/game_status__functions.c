// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from roborts_msgs:msg/GameStatus.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/game_status__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


bool
roborts_msgs__msg__GameStatus__init(roborts_msgs__msg__GameStatus * msg)
{
  if (!msg) {
    return false;
  }
  // game_status
  // remaining_time
  return true;
}

void
roborts_msgs__msg__GameStatus__fini(roborts_msgs__msg__GameStatus * msg)
{
  if (!msg) {
    return;
  }
  // game_status
  // remaining_time
}

bool
roborts_msgs__msg__GameStatus__are_equal(const roborts_msgs__msg__GameStatus * lhs, const roborts_msgs__msg__GameStatus * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // game_status
  if (lhs->game_status != rhs->game_status) {
    return false;
  }
  // remaining_time
  if (lhs->remaining_time != rhs->remaining_time) {
    return false;
  }
  return true;
}

bool
roborts_msgs__msg__GameStatus__copy(
  const roborts_msgs__msg__GameStatus * input,
  roborts_msgs__msg__GameStatus * output)
{
  if (!input || !output) {
    return false;
  }
  // game_status
  output->game_status = input->game_status;
  // remaining_time
  output->remaining_time = input->remaining_time;
  return true;
}

roborts_msgs__msg__GameStatus *
roborts_msgs__msg__GameStatus__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameStatus * msg = (roborts_msgs__msg__GameStatus *)allocator.allocate(sizeof(roborts_msgs__msg__GameStatus), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(roborts_msgs__msg__GameStatus));
  bool success = roborts_msgs__msg__GameStatus__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
roborts_msgs__msg__GameStatus__destroy(roborts_msgs__msg__GameStatus * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    roborts_msgs__msg__GameStatus__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
roborts_msgs__msg__GameStatus__Sequence__init(roborts_msgs__msg__GameStatus__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameStatus * data = NULL;

  if (size) {
    data = (roborts_msgs__msg__GameStatus *)allocator.zero_allocate(size, sizeof(roborts_msgs__msg__GameStatus), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = roborts_msgs__msg__GameStatus__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        roborts_msgs__msg__GameStatus__fini(&data[i - 1]);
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
roborts_msgs__msg__GameStatus__Sequence__fini(roborts_msgs__msg__GameStatus__Sequence * array)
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
      roborts_msgs__msg__GameStatus__fini(&array->data[i]);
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

roborts_msgs__msg__GameStatus__Sequence *
roborts_msgs__msg__GameStatus__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameStatus__Sequence * array = (roborts_msgs__msg__GameStatus__Sequence *)allocator.allocate(sizeof(roborts_msgs__msg__GameStatus__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = roborts_msgs__msg__GameStatus__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
roborts_msgs__msg__GameStatus__Sequence__destroy(roborts_msgs__msg__GameStatus__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    roborts_msgs__msg__GameStatus__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
roborts_msgs__msg__GameStatus__Sequence__are_equal(const roborts_msgs__msg__GameStatus__Sequence * lhs, const roborts_msgs__msg__GameStatus__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!roborts_msgs__msg__GameStatus__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
roborts_msgs__msg__GameStatus__Sequence__copy(
  const roborts_msgs__msg__GameStatus__Sequence * input,
  roborts_msgs__msg__GameStatus__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(roborts_msgs__msg__GameStatus);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    roborts_msgs__msg__GameStatus * data =
      (roborts_msgs__msg__GameStatus *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!roborts_msgs__msg__GameStatus__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          roborts_msgs__msg__GameStatus__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!roborts_msgs__msg__GameStatus__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
