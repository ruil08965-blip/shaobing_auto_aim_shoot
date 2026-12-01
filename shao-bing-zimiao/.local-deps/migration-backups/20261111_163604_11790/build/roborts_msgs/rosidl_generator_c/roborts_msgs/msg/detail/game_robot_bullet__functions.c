// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from roborts_msgs:msg/GameRobotBullet.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/game_robot_bullet__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


bool
roborts_msgs__msg__GameRobotBullet__init(roborts_msgs__msg__GameRobotBullet * msg)
{
  if (!msg) {
    return false;
  }
  // red1
  // red2
  // blue1
  // blue2
  return true;
}

void
roborts_msgs__msg__GameRobotBullet__fini(roborts_msgs__msg__GameRobotBullet * msg)
{
  if (!msg) {
    return;
  }
  // red1
  // red2
  // blue1
  // blue2
}

bool
roborts_msgs__msg__GameRobotBullet__are_equal(const roborts_msgs__msg__GameRobotBullet * lhs, const roborts_msgs__msg__GameRobotBullet * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // red1
  if (lhs->red1 != rhs->red1) {
    return false;
  }
  // red2
  if (lhs->red2 != rhs->red2) {
    return false;
  }
  // blue1
  if (lhs->blue1 != rhs->blue1) {
    return false;
  }
  // blue2
  if (lhs->blue2 != rhs->blue2) {
    return false;
  }
  return true;
}

bool
roborts_msgs__msg__GameRobotBullet__copy(
  const roborts_msgs__msg__GameRobotBullet * input,
  roborts_msgs__msg__GameRobotBullet * output)
{
  if (!input || !output) {
    return false;
  }
  // red1
  output->red1 = input->red1;
  // red2
  output->red2 = input->red2;
  // blue1
  output->blue1 = input->blue1;
  // blue2
  output->blue2 = input->blue2;
  return true;
}

roborts_msgs__msg__GameRobotBullet *
roborts_msgs__msg__GameRobotBullet__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameRobotBullet * msg = (roborts_msgs__msg__GameRobotBullet *)allocator.allocate(sizeof(roborts_msgs__msg__GameRobotBullet), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(roborts_msgs__msg__GameRobotBullet));
  bool success = roborts_msgs__msg__GameRobotBullet__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
roborts_msgs__msg__GameRobotBullet__destroy(roborts_msgs__msg__GameRobotBullet * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    roborts_msgs__msg__GameRobotBullet__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
roborts_msgs__msg__GameRobotBullet__Sequence__init(roborts_msgs__msg__GameRobotBullet__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameRobotBullet * data = NULL;

  if (size) {
    data = (roborts_msgs__msg__GameRobotBullet *)allocator.zero_allocate(size, sizeof(roborts_msgs__msg__GameRobotBullet), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = roborts_msgs__msg__GameRobotBullet__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        roborts_msgs__msg__GameRobotBullet__fini(&data[i - 1]);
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
roborts_msgs__msg__GameRobotBullet__Sequence__fini(roborts_msgs__msg__GameRobotBullet__Sequence * array)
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
      roborts_msgs__msg__GameRobotBullet__fini(&array->data[i]);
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

roborts_msgs__msg__GameRobotBullet__Sequence *
roborts_msgs__msg__GameRobotBullet__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameRobotBullet__Sequence * array = (roborts_msgs__msg__GameRobotBullet__Sequence *)allocator.allocate(sizeof(roborts_msgs__msg__GameRobotBullet__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = roborts_msgs__msg__GameRobotBullet__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
roborts_msgs__msg__GameRobotBullet__Sequence__destroy(roborts_msgs__msg__GameRobotBullet__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    roborts_msgs__msg__GameRobotBullet__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
roborts_msgs__msg__GameRobotBullet__Sequence__are_equal(const roborts_msgs__msg__GameRobotBullet__Sequence * lhs, const roborts_msgs__msg__GameRobotBullet__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!roborts_msgs__msg__GameRobotBullet__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
roborts_msgs__msg__GameRobotBullet__Sequence__copy(
  const roborts_msgs__msg__GameRobotBullet__Sequence * input,
  roborts_msgs__msg__GameRobotBullet__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(roborts_msgs__msg__GameRobotBullet);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    roborts_msgs__msg__GameRobotBullet * data =
      (roborts_msgs__msg__GameRobotBullet *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!roborts_msgs__msg__GameRobotBullet__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          roborts_msgs__msg__GameRobotBullet__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!roborts_msgs__msg__GameRobotBullet__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
