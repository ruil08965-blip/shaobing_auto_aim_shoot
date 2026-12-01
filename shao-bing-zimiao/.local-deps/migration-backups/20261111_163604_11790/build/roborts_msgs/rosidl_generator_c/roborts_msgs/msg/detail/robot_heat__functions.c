// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from roborts_msgs:msg/RobotHeat.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/robot_heat__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


bool
roborts_msgs__msg__RobotHeat__init(roborts_msgs__msg__RobotHeat * msg)
{
  if (!msg) {
    return false;
  }
  // buffer_energy
  // shooter_17mm_barrel_heat
  // shooter_42mm_barrel_heat
  return true;
}

void
roborts_msgs__msg__RobotHeat__fini(roborts_msgs__msg__RobotHeat * msg)
{
  if (!msg) {
    return;
  }
  // buffer_energy
  // shooter_17mm_barrel_heat
  // shooter_42mm_barrel_heat
}

bool
roborts_msgs__msg__RobotHeat__are_equal(const roborts_msgs__msg__RobotHeat * lhs, const roborts_msgs__msg__RobotHeat * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // buffer_energy
  if (lhs->buffer_energy != rhs->buffer_energy) {
    return false;
  }
  // shooter_17mm_barrel_heat
  if (lhs->shooter_17mm_barrel_heat != rhs->shooter_17mm_barrel_heat) {
    return false;
  }
  // shooter_42mm_barrel_heat
  if (lhs->shooter_42mm_barrel_heat != rhs->shooter_42mm_barrel_heat) {
    return false;
  }
  return true;
}

bool
roborts_msgs__msg__RobotHeat__copy(
  const roborts_msgs__msg__RobotHeat * input,
  roborts_msgs__msg__RobotHeat * output)
{
  if (!input || !output) {
    return false;
  }
  // buffer_energy
  output->buffer_energy = input->buffer_energy;
  // shooter_17mm_barrel_heat
  output->shooter_17mm_barrel_heat = input->shooter_17mm_barrel_heat;
  // shooter_42mm_barrel_heat
  output->shooter_42mm_barrel_heat = input->shooter_42mm_barrel_heat;
  return true;
}

roborts_msgs__msg__RobotHeat *
roborts_msgs__msg__RobotHeat__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__RobotHeat * msg = (roborts_msgs__msg__RobotHeat *)allocator.allocate(sizeof(roborts_msgs__msg__RobotHeat), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(roborts_msgs__msg__RobotHeat));
  bool success = roborts_msgs__msg__RobotHeat__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
roborts_msgs__msg__RobotHeat__destroy(roborts_msgs__msg__RobotHeat * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    roborts_msgs__msg__RobotHeat__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
roborts_msgs__msg__RobotHeat__Sequence__init(roborts_msgs__msg__RobotHeat__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__RobotHeat * data = NULL;

  if (size) {
    data = (roborts_msgs__msg__RobotHeat *)allocator.zero_allocate(size, sizeof(roborts_msgs__msg__RobotHeat), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = roborts_msgs__msg__RobotHeat__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        roborts_msgs__msg__RobotHeat__fini(&data[i - 1]);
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
roborts_msgs__msg__RobotHeat__Sequence__fini(roborts_msgs__msg__RobotHeat__Sequence * array)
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
      roborts_msgs__msg__RobotHeat__fini(&array->data[i]);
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

roborts_msgs__msg__RobotHeat__Sequence *
roborts_msgs__msg__RobotHeat__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__RobotHeat__Sequence * array = (roborts_msgs__msg__RobotHeat__Sequence *)allocator.allocate(sizeof(roborts_msgs__msg__RobotHeat__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = roborts_msgs__msg__RobotHeat__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
roborts_msgs__msg__RobotHeat__Sequence__destroy(roborts_msgs__msg__RobotHeat__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    roborts_msgs__msg__RobotHeat__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
roborts_msgs__msg__RobotHeat__Sequence__are_equal(const roborts_msgs__msg__RobotHeat__Sequence * lhs, const roborts_msgs__msg__RobotHeat__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!roborts_msgs__msg__RobotHeat__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
roborts_msgs__msg__RobotHeat__Sequence__copy(
  const roborts_msgs__msg__RobotHeat__Sequence * input,
  roborts_msgs__msg__RobotHeat__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(roborts_msgs__msg__RobotHeat);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    roborts_msgs__msg__RobotHeat * data =
      (roborts_msgs__msg__RobotHeat *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!roborts_msgs__msg__RobotHeat__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          roborts_msgs__msg__RobotHeat__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!roborts_msgs__msg__RobotHeat__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
