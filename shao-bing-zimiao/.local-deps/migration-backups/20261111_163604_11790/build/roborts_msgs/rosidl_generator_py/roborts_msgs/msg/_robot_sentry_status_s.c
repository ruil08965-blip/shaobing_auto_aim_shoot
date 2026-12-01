// generated from rosidl_generator_py/resource/_idl_support.c.em
// with input from roborts_msgs:msg/RobotSentryStatus.idl
// generated code does not contain a copyright notice
#define NPY_NO_DEPRECATED_API NPY_1_7_API_VERSION
#include <Python.h>
#include <stdbool.h>
#ifndef _WIN32
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "numpy/ndarrayobject.h"
#ifndef _WIN32
# pragma GCC diagnostic pop
#endif
#include "rosidl_runtime_c/visibility_control.h"
#include "roborts_msgs/msg/detail/robot_sentry_status__struct.h"
#include "roborts_msgs/msg/detail/robot_sentry_status__functions.h"


ROSIDL_GENERATOR_C_EXPORT
bool roborts_msgs__msg__robot_sentry_status__convert_from_py(PyObject * _pymsg, void * _ros_message)
{
  // check that the passed message is of the expected Python class
  {
    char full_classname_dest[56];
    {
      char * class_name = NULL;
      char * module_name = NULL;
      {
        PyObject * class_attr = PyObject_GetAttrString(_pymsg, "__class__");
        if (class_attr) {
          PyObject * name_attr = PyObject_GetAttrString(class_attr, "__name__");
          if (name_attr) {
            class_name = (char *)PyUnicode_1BYTE_DATA(name_attr);
            Py_DECREF(name_attr);
          }
          PyObject * module_attr = PyObject_GetAttrString(class_attr, "__module__");
          if (module_attr) {
            module_name = (char *)PyUnicode_1BYTE_DATA(module_attr);
            Py_DECREF(module_attr);
          }
          Py_DECREF(class_attr);
        }
      }
      if (!class_name || !module_name) {
        return false;
      }
      snprintf(full_classname_dest, sizeof(full_classname_dest), "%s.%s", module_name, class_name);
    }
    assert(strncmp("roborts_msgs.msg._robot_sentry_status.RobotSentryStatus", full_classname_dest, 55) == 0);
  }
  roborts_msgs__msg__RobotSentryStatus * ros_message = _ros_message;
  {  // allowed_fire_count
    PyObject * field = PyObject_GetAttrString(_pymsg, "allowed_fire_count");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->allowed_fire_count = PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // remote_fire_exchange_count
    PyObject * field = PyObject_GetAttrString(_pymsg, "remote_fire_exchange_count");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->remote_fire_exchange_count = (uint8_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // remote_health_exchange_count
    PyObject * field = PyObject_GetAttrString(_pymsg, "remote_health_exchange_count");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->remote_health_exchange_count = (uint8_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // can_confirm_free_revive
    PyObject * field = PyObject_GetAttrString(_pymsg, "can_confirm_free_revive");
    if (!field) {
      return false;
    }
    assert(PyBool_Check(field));
    ros_message->can_confirm_free_revive = (Py_True == field);
    Py_DECREF(field);
  }
  {  // can_exchange_immediate_revive
    PyObject * field = PyObject_GetAttrString(_pymsg, "can_exchange_immediate_revive");
    if (!field) {
      return false;
    }
    assert(PyBool_Check(field));
    ros_message->can_exchange_immediate_revive = (Py_True == field);
    Py_DECREF(field);
  }
  {  // immediate_revive_cost
    PyObject * field = PyObject_GetAttrString(_pymsg, "immediate_revive_cost");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->immediate_revive_cost = (uint16_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // reserved
    PyObject * field = PyObject_GetAttrString(_pymsg, "reserved");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->reserved = (uint8_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // is_out_of_combat
    PyObject * field = PyObject_GetAttrString(_pymsg, "is_out_of_combat");
    if (!field) {
      return false;
    }
    assert(PyBool_Check(field));
    ros_message->is_out_of_combat = (Py_True == field);
    Py_DECREF(field);
  }
  {  // team_17mm_fire_remaining
    PyObject * field = PyObject_GetAttrString(_pymsg, "team_17mm_fire_remaining");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->team_17mm_fire_remaining = (uint16_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // reserved_1
    PyObject * field = PyObject_GetAttrString(_pymsg, "reserved_1");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->reserved_1 = (uint8_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }

  return true;
}

ROSIDL_GENERATOR_C_EXPORT
PyObject * roborts_msgs__msg__robot_sentry_status__convert_to_py(void * raw_ros_message)
{
  /* NOTE(esteve): Call constructor of RobotSentryStatus */
  PyObject * _pymessage = NULL;
  {
    PyObject * pymessage_module = PyImport_ImportModule("roborts_msgs.msg._robot_sentry_status");
    assert(pymessage_module);
    PyObject * pymessage_class = PyObject_GetAttrString(pymessage_module, "RobotSentryStatus");
    assert(pymessage_class);
    Py_DECREF(pymessage_module);
    _pymessage = PyObject_CallObject(pymessage_class, NULL);
    Py_DECREF(pymessage_class);
    if (!_pymessage) {
      return NULL;
    }
  }
  roborts_msgs__msg__RobotSentryStatus * ros_message = (roborts_msgs__msg__RobotSentryStatus *)raw_ros_message;
  {  // allowed_fire_count
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->allowed_fire_count);
    {
      int rc = PyObject_SetAttrString(_pymessage, "allowed_fire_count", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // remote_fire_exchange_count
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->remote_fire_exchange_count);
    {
      int rc = PyObject_SetAttrString(_pymessage, "remote_fire_exchange_count", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // remote_health_exchange_count
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->remote_health_exchange_count);
    {
      int rc = PyObject_SetAttrString(_pymessage, "remote_health_exchange_count", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // can_confirm_free_revive
    PyObject * field = NULL;
    field = PyBool_FromLong(ros_message->can_confirm_free_revive ? 1 : 0);
    {
      int rc = PyObject_SetAttrString(_pymessage, "can_confirm_free_revive", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // can_exchange_immediate_revive
    PyObject * field = NULL;
    field = PyBool_FromLong(ros_message->can_exchange_immediate_revive ? 1 : 0);
    {
      int rc = PyObject_SetAttrString(_pymessage, "can_exchange_immediate_revive", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // immediate_revive_cost
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->immediate_revive_cost);
    {
      int rc = PyObject_SetAttrString(_pymessage, "immediate_revive_cost", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // reserved
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->reserved);
    {
      int rc = PyObject_SetAttrString(_pymessage, "reserved", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // is_out_of_combat
    PyObject * field = NULL;
    field = PyBool_FromLong(ros_message->is_out_of_combat ? 1 : 0);
    {
      int rc = PyObject_SetAttrString(_pymessage, "is_out_of_combat", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // team_17mm_fire_remaining
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->team_17mm_fire_remaining);
    {
      int rc = PyObject_SetAttrString(_pymessage, "team_17mm_fire_remaining", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // reserved_1
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->reserved_1);
    {
      int rc = PyObject_SetAttrString(_pymessage, "reserved_1", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }

  // ownership of _pymessage is transferred to the caller
  return _pymessage;
}
