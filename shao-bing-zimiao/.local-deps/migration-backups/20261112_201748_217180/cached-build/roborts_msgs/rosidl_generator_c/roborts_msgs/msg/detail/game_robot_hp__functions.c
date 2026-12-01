// generated from rosidl_generator_c/resource/idl__functions.c.em
// with input from roborts_msgs:msg/GameRobotHP.idl
// generated code does not contain a copyright notice
#include "roborts_msgs/msg/detail/game_robot_hp__functions.h"

#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "rcutils/allocator.h"


bool
roborts_msgs__msg__GameRobotHP__init(roborts_msgs__msg__GameRobotHP * msg)
{
  if (!msg) {
    return false;
  }
  // ally_1_robot_hp
  // ally_2_robot_hp
  // ally_3_robot_hp
  // ally_4_robot_hp
  // reserved
  // ally_7_robot_hp
  // ally_outpost_hp
  // ally_base_hp
  return true;
}

void
roborts_msgs__msg__GameRobotHP__fini(roborts_msgs__msg__GameRobotHP * msg)
{
  if (!msg) {
    return;
  }
  // ally_1_robot_hp
  // ally_2_robot_hp
  // ally_3_robot_hp
  // ally_4_robot_hp
  // reserved
  // ally_7_robot_hp
  // ally_outpost_hp
  // ally_base_hp
}

bool
roborts_msgs__msg__GameRobotHP__are_equal(const roborts_msgs__msg__GameRobotHP * lhs, const roborts_msgs__msg__GameRobotHP * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  // ally_1_robot_hp
  if (lhs->ally_1_robot_hp != rhs->ally_1_robot_hp) {
    return false;
  }
  // ally_2_robot_hp
  if (lhs->ally_2_robot_hp != rhs->ally_2_robot_hp) {
    return false;
  }
  // ally_3_robot_hp
  if (lhs->ally_3_robot_hp != rhs->ally_3_robot_hp) {
    return false;
  }
  // ally_4_robot_hp
  if (lhs->ally_4_robot_hp != rhs->ally_4_robot_hp) {
    return false;
  }
  // reserved
  if (lhs->reserved != rhs->reserved) {
    return false;
  }
  // ally_7_robot_hp
  if (lhs->ally_7_robot_hp != rhs->ally_7_robot_hp) {
    return false;
  }
  // ally_outpost_hp
  if (lhs->ally_outpost_hp != rhs->ally_outpost_hp) {
    return false;
  }
  // ally_base_hp
  if (lhs->ally_base_hp != rhs->ally_base_hp) {
    return false;
  }
  return true;
}

bool
roborts_msgs__msg__GameRobotHP__copy(
  const roborts_msgs__msg__GameRobotHP * input,
  roborts_msgs__msg__GameRobotHP * output)
{
  if (!input || !output) {
    return false;
  }
  // ally_1_robot_hp
  output->ally_1_robot_hp = input->ally_1_robot_hp;
  // ally_2_robot_hp
  output->ally_2_robot_hp = input->ally_2_robot_hp;
  // ally_3_robot_hp
  output->ally_3_robot_hp = input->ally_3_robot_hp;
  // ally_4_robot_hp
  output->ally_4_robot_hp = input->ally_4_robot_hp;
  // reserved
  output->reserved = input->reserved;
  // ally_7_robot_hp
  output->ally_7_robot_hp = input->ally_7_robot_hp;
  // ally_outpost_hp
  output->ally_outpost_hp = input->ally_outpost_hp;
  // ally_base_hp
  output->ally_base_hp = input->ally_base_hp;
  return true;
}

roborts_msgs__msg__GameRobotHP *
roborts_msgs__msg__GameRobotHP__create()
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameRobotHP * msg = (roborts_msgs__msg__GameRobotHP *)allocator.allocate(sizeof(roborts_msgs__msg__GameRobotHP), allocator.state);
  if (!msg) {
    return NULL;
  }
  memset(msg, 0, sizeof(roborts_msgs__msg__GameRobotHP));
  bool success = roborts_msgs__msg__GameRobotHP__init(msg);
  if (!success) {
    allocator.deallocate(msg, allocator.state);
    return NULL;
  }
  return msg;
}

void
roborts_msgs__msg__GameRobotHP__destroy(roborts_msgs__msg__GameRobotHP * msg)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (msg) {
    roborts_msgs__msg__GameRobotHP__fini(msg);
  }
  allocator.deallocate(msg, allocator.state);
}


bool
roborts_msgs__msg__GameRobotHP__Sequence__init(roborts_msgs__msg__GameRobotHP__Sequence * array, size_t size)
{
  if (!array) {
    return false;
  }
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameRobotHP * data = NULL;

  if (size) {
    data = (roborts_msgs__msg__GameRobotHP *)allocator.zero_allocate(size, sizeof(roborts_msgs__msg__GameRobotHP), allocator.state);
    if (!data) {
      return false;
    }
    // initialize all array elements
    size_t i;
    for (i = 0; i < size; ++i) {
      bool success = roborts_msgs__msg__GameRobotHP__init(&data[i]);
      if (!success) {
        break;
      }
    }
    if (i < size) {
      // if initialization failed finalize the already initialized array elements
      for (; i > 0; --i) {
        roborts_msgs__msg__GameRobotHP__fini(&data[i - 1]);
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
roborts_msgs__msg__GameRobotHP__Sequence__fini(roborts_msgs__msg__GameRobotHP__Sequence * array)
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
      roborts_msgs__msg__GameRobotHP__fini(&array->data[i]);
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

roborts_msgs__msg__GameRobotHP__Sequence *
roborts_msgs__msg__GameRobotHP__Sequence__create(size_t size)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  roborts_msgs__msg__GameRobotHP__Sequence * array = (roborts_msgs__msg__GameRobotHP__Sequence *)allocator.allocate(sizeof(roborts_msgs__msg__GameRobotHP__Sequence), allocator.state);
  if (!array) {
    return NULL;
  }
  bool success = roborts_msgs__msg__GameRobotHP__Sequence__init(array, size);
  if (!success) {
    allocator.deallocate(array, allocator.state);
    return NULL;
  }
  return array;
}

void
roborts_msgs__msg__GameRobotHP__Sequence__destroy(roborts_msgs__msg__GameRobotHP__Sequence * array)
{
  rcutils_allocator_t allocator = rcutils_get_default_allocator();
  if (array) {
    roborts_msgs__msg__GameRobotHP__Sequence__fini(array);
  }
  allocator.deallocate(array, allocator.state);
}

bool
roborts_msgs__msg__GameRobotHP__Sequence__are_equal(const roborts_msgs__msg__GameRobotHP__Sequence * lhs, const roborts_msgs__msg__GameRobotHP__Sequence * rhs)
{
  if (!lhs || !rhs) {
    return false;
  }
  if (lhs->size != rhs->size) {
    return false;
  }
  for (size_t i = 0; i < lhs->size; ++i) {
    if (!roborts_msgs__msg__GameRobotHP__are_equal(&(lhs->data[i]), &(rhs->data[i]))) {
      return false;
    }
  }
  return true;
}

bool
roborts_msgs__msg__GameRobotHP__Sequence__copy(
  const roborts_msgs__msg__GameRobotHP__Sequence * input,
  roborts_msgs__msg__GameRobotHP__Sequence * output)
{
  if (!input || !output) {
    return false;
  }
  if (output->capacity < input->size) {
    const size_t allocation_size =
      input->size * sizeof(roborts_msgs__msg__GameRobotHP);
    rcutils_allocator_t allocator = rcutils_get_default_allocator();
    roborts_msgs__msg__GameRobotHP * data =
      (roborts_msgs__msg__GameRobotHP *)allocator.reallocate(
      output->data, allocation_size, allocator.state);
    if (!data) {
      return false;
    }
    // If reallocation succeeded, memory may or may not have been moved
    // to fulfill the allocation request, invalidating output->data.
    output->data = data;
    for (size_t i = output->capacity; i < input->size; ++i) {
      if (!roborts_msgs__msg__GameRobotHP__init(&output->data[i])) {
        // If initialization of any new item fails, roll back
        // all previously initialized items. Existing items
        // in output are to be left unmodified.
        for (; i-- > output->capacity; ) {
          roborts_msgs__msg__GameRobotHP__fini(&output->data[i]);
        }
        return false;
      }
    }
    output->capacity = input->size;
  }
  output->size = input->size;
  for (size_t i = 0; i < input->size; ++i) {
    if (!roborts_msgs__msg__GameRobotHP__copy(
        &(input->data[i]), &(output->data[i])))
    {
      return false;
    }
  }
  return true;
}
