// generated from rosidl_generator_py/resource/_idl_support.c.em
// with input from roborts_msgs:msg/RobotHeat.idl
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
#include "roborts_msgs/msg/detail/robot_heat__struct.h"
#include "roborts_msgs/msg/detail/robot_heat__functions.h"


ROSIDL_GENERATOR_C_EXPORT
bool roborts_msgs__msg__robot_heat__convert_from_py(PyObject * _pymsg, void * _ros_message)
{
  // check that the passed message is of the expected Python class
  {
    char full_classname_dest[39];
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
    assert(strncmp("roborts_msgs.msg._robot_heat.RobotHeat", full_classname_dest, 38) == 0);
  }
  roborts_msgs__msg__RobotHeat * ros_message = _ros_message;
  {  // buffer_energy
    PyObject * field = PyObject_GetAttrString(_pymsg, "buffer_energy");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->buffer_energy = (uint16_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // shooter_17mm_barrel_heat
    PyObject * field = PyObject_GetAttrString(_pymsg, "shooter_17mm_barrel_heat");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->shooter_17mm_barrel_heat = (uint16_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }
  {  // shooter_42mm_barrel_heat
    PyObject * field = PyObject_GetAttrString(_pymsg, "shooter_42mm_barrel_heat");
    if (!field) {
      return false;
    }
    assert(PyLong_Check(field));
    ros_message->shooter_42mm_barrel_heat = (uint16_t)PyLong_AsUnsignedLong(field);
    Py_DECREF(field);
  }

  return true;
}

ROSIDL_GENERATOR_C_EXPORT
PyObject * roborts_msgs__msg__robot_heat__convert_to_py(void * raw_ros_message)
{
  /* NOTE(esteve): Call constructor of RobotHeat */
  PyObject * _pymessage = NULL;
  {
    PyObject * pymessage_module = PyImport_ImportModule("roborts_msgs.msg._robot_heat");
    assert(pymessage_module);
    PyObject * pymessage_class = PyObject_GetAttrString(pymessage_module, "RobotHeat");
    assert(pymessage_class);
    Py_DECREF(pymessage_module);
    _pymessage = PyObject_CallObject(pymessage_class, NULL);
    Py_DECREF(pymessage_class);
    if (!_pymessage) {
      return NULL;
    }
  }
  roborts_msgs__msg__RobotHeat * ros_message = (roborts_msgs__msg__RobotHeat *)raw_ros_message;
  {  // buffer_energy
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->buffer_energy);
    {
      int rc = PyObject_SetAttrString(_pymessage, "buffer_energy", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // shooter_17mm_barrel_heat
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->shooter_17mm_barrel_heat);
    {
      int rc = PyObject_SetAttrString(_pymessage, "shooter_17mm_barrel_heat", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }
  {  // shooter_42mm_barrel_heat
    PyObject * field = NULL;
    field = PyLong_FromUnsignedLong(ros_message->shooter_42mm_barrel_heat);
    {
      int rc = PyObject_SetAttrString(_pymessage, "shooter_42mm_barrel_heat", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }

  // ownership of _pymessage is transferred to the caller
  return _pymessage;
}
