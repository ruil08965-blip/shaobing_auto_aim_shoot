// generated from rosidl_generator_py/resource/_idl_support.c.em
// with input from roborts_msgs:srv/FricWhl.idl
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
#include "roborts_msgs/srv/detail/fric_whl__struct.h"
#include "roborts_msgs/srv/detail/fric_whl__functions.h"


ROSIDL_GENERATOR_C_EXPORT
bool roborts_msgs__srv__fric_whl__request__convert_from_py(PyObject * _pymsg, void * _ros_message)
{
  // check that the passed message is of the expected Python class
  {
    char full_classname_dest[43];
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
    assert(strncmp("roborts_msgs.srv._fric_whl.FricWhl_Request", full_classname_dest, 42) == 0);
  }
  roborts_msgs__srv__FricWhl_Request * ros_message = _ros_message;
  {  // open
    PyObject * field = PyObject_GetAttrString(_pymsg, "open");
    if (!field) {
      return false;
    }
    assert(PyBool_Check(field));
    ros_message->open = (Py_True == field);
    Py_DECREF(field);
  }

  return true;
}

ROSIDL_GENERATOR_C_EXPORT
PyObject * roborts_msgs__srv__fric_whl__request__convert_to_py(void * raw_ros_message)
{
  /* NOTE(esteve): Call constructor of FricWhl_Request */
  PyObject * _pymessage = NULL;
  {
    PyObject * pymessage_module = PyImport_ImportModule("roborts_msgs.srv._fric_whl");
    assert(pymessage_module);
    PyObject * pymessage_class = PyObject_GetAttrString(pymessage_module, "FricWhl_Request");
    assert(pymessage_class);
    Py_DECREF(pymessage_module);
    _pymessage = PyObject_CallObject(pymessage_class, NULL);
    Py_DECREF(pymessage_class);
    if (!_pymessage) {
      return NULL;
    }
  }
  roborts_msgs__srv__FricWhl_Request * ros_message = (roborts_msgs__srv__FricWhl_Request *)raw_ros_message;
  {  // open
    PyObject * field = NULL;
    field = PyBool_FromLong(ros_message->open ? 1 : 0);
    {
      int rc = PyObject_SetAttrString(_pymessage, "open", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }

  // ownership of _pymessage is transferred to the caller
  return _pymessage;
}

#define NPY_NO_DEPRECATED_API NPY_1_7_API_VERSION
// already included above
// #include <Python.h>
// already included above
// #include <stdbool.h>
// already included above
// #include "numpy/ndarrayobject.h"
// already included above
// #include "rosidl_runtime_c/visibility_control.h"
// already included above
// #include "roborts_msgs/srv/detail/fric_whl__struct.h"
// already included above
// #include "roborts_msgs/srv/detail/fric_whl__functions.h"


ROSIDL_GENERATOR_C_EXPORT
bool roborts_msgs__srv__fric_whl__response__convert_from_py(PyObject * _pymsg, void * _ros_message)
{
  // check that the passed message is of the expected Python class
  {
    char full_classname_dest[44];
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
    assert(strncmp("roborts_msgs.srv._fric_whl.FricWhl_Response", full_classname_dest, 43) == 0);
  }
  roborts_msgs__srv__FricWhl_Response * ros_message = _ros_message;
  {  // received
    PyObject * field = PyObject_GetAttrString(_pymsg, "received");
    if (!field) {
      return false;
    }
    assert(PyBool_Check(field));
    ros_message->received = (Py_True == field);
    Py_DECREF(field);
  }

  return true;
}

ROSIDL_GENERATOR_C_EXPORT
PyObject * roborts_msgs__srv__fric_whl__response__convert_to_py(void * raw_ros_message)
{
  /* NOTE(esteve): Call constructor of FricWhl_Response */
  PyObject * _pymessage = NULL;
  {
    PyObject * pymessage_module = PyImport_ImportModule("roborts_msgs.srv._fric_whl");
    assert(pymessage_module);
    PyObject * pymessage_class = PyObject_GetAttrString(pymessage_module, "FricWhl_Response");
    assert(pymessage_class);
    Py_DECREF(pymessage_module);
    _pymessage = PyObject_CallObject(pymessage_class, NULL);
    Py_DECREF(pymessage_class);
    if (!_pymessage) {
      return NULL;
    }
  }
  roborts_msgs__srv__FricWhl_Response * ros_message = (roborts_msgs__srv__FricWhl_Response *)raw_ros_message;
  {  // received
    PyObject * field = NULL;
    field = PyBool_FromLong(ros_message->received ? 1 : 0);
    {
      int rc = PyObject_SetAttrString(_pymessage, "received", field);
      Py_DECREF(field);
      if (rc) {
        return NULL;
      }
    }
  }

  // ownership of _pymessage is transferred to the caller
  return _pymessage;
}
