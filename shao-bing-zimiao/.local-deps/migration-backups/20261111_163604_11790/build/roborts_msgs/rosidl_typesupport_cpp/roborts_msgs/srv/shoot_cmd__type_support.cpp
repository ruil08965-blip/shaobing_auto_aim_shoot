// generated from rosidl_typesupport_cpp/resource/idl__type_support.cpp.em
// with input from roborts_msgs:srv/ShootCmd.idl
// generated code does not contain a copyright notice

#include "cstddef"
#include "rosidl_runtime_c/message_type_support_struct.h"
#include "roborts_msgs/srv/detail/shoot_cmd__struct.hpp"
#include "rosidl_typesupport_cpp/identifier.hpp"
#include "rosidl_typesupport_cpp/message_type_support.hpp"
#include "rosidl_typesupport_c/type_support_map.h"
#include "rosidl_typesupport_cpp/message_type_support_dispatch.hpp"
#include "rosidl_typesupport_cpp/visibility_control.h"
#include "rosidl_typesupport_interface/macros.h"

namespace roborts_msgs
{

namespace srv
{

namespace rosidl_typesupport_cpp
{

typedef struct _ShootCmd_Request_type_support_ids_t
{
  const char * typesupport_identifier[2];
} _ShootCmd_Request_type_support_ids_t;

static const _ShootCmd_Request_type_support_ids_t _ShootCmd_Request_message_typesupport_ids = {
  {
    "rosidl_typesupport_fastrtps_cpp",  // ::rosidl_typesupport_fastrtps_cpp::typesupport_identifier,
    "rosidl_typesupport_introspection_cpp",  // ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  }
};

typedef struct _ShootCmd_Request_type_support_symbol_names_t
{
  const char * symbol_name[2];
} _ShootCmd_Request_type_support_symbol_names_t;

#define STRINGIFY_(s) #s
#define STRINGIFY(s) STRINGIFY_(s)

static const _ShootCmd_Request_type_support_symbol_names_t _ShootCmd_Request_message_typesupport_symbol_names = {
  {
    STRINGIFY(ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, roborts_msgs, srv, ShootCmd_Request)),
    STRINGIFY(ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, roborts_msgs, srv, ShootCmd_Request)),
  }
};

typedef struct _ShootCmd_Request_type_support_data_t
{
  void * data[2];
} _ShootCmd_Request_type_support_data_t;

static _ShootCmd_Request_type_support_data_t _ShootCmd_Request_message_typesupport_data = {
  {
    0,  // will store the shared library later
    0,  // will store the shared library later
  }
};

static const type_support_map_t _ShootCmd_Request_message_typesupport_map = {
  2,
  "roborts_msgs",
  &_ShootCmd_Request_message_typesupport_ids.typesupport_identifier[0],
  &_ShootCmd_Request_message_typesupport_symbol_names.symbol_name[0],
  &_ShootCmd_Request_message_typesupport_data.data[0],
};

static const rosidl_message_type_support_t ShootCmd_Request_message_type_support_handle = {
  ::rosidl_typesupport_cpp::typesupport_identifier,
  reinterpret_cast<const type_support_map_t *>(&_ShootCmd_Request_message_typesupport_map),
  ::rosidl_typesupport_cpp::get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_cpp

}  // namespace srv

}  // namespace roborts_msgs

namespace rosidl_typesupport_cpp
{

template<>
ROSIDL_TYPESUPPORT_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<roborts_msgs::srv::ShootCmd_Request>()
{
  return &::roborts_msgs::srv::rosidl_typesupport_cpp::ShootCmd_Request_message_type_support_handle;
}

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_cpp, roborts_msgs, srv, ShootCmd_Request)() {
  return get_message_type_support_handle<roborts_msgs::srv::ShootCmd_Request>();
}

#ifdef __cplusplus
}
#endif
}  // namespace rosidl_typesupport_cpp

// already included above
// #include "cstddef"
// already included above
// #include "rosidl_runtime_c/message_type_support_struct.h"
// already included above
// #include "roborts_msgs/srv/detail/shoot_cmd__struct.hpp"
// already included above
// #include "rosidl_typesupport_cpp/identifier.hpp"
// already included above
// #include "rosidl_typesupport_cpp/message_type_support.hpp"
// already included above
// #include "rosidl_typesupport_c/type_support_map.h"
// already included above
// #include "rosidl_typesupport_cpp/message_type_support_dispatch.hpp"
// already included above
// #include "rosidl_typesupport_cpp/visibility_control.h"
// already included above
// #include "rosidl_typesupport_interface/macros.h"

namespace roborts_msgs
{

namespace srv
{

namespace rosidl_typesupport_cpp
{

typedef struct _ShootCmd_Response_type_support_ids_t
{
  const char * typesupport_identifier[2];
} _ShootCmd_Response_type_support_ids_t;

static const _ShootCmd_Response_type_support_ids_t _ShootCmd_Response_message_typesupport_ids = {
  {
    "rosidl_typesupport_fastrtps_cpp",  // ::rosidl_typesupport_fastrtps_cpp::typesupport_identifier,
    "rosidl_typesupport_introspection_cpp",  // ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  }
};

typedef struct _ShootCmd_Response_type_support_symbol_names_t
{
  const char * symbol_name[2];
} _ShootCmd_Response_type_support_symbol_names_t;

#define STRINGIFY_(s) #s
#define STRINGIFY(s) STRINGIFY_(s)

static const _ShootCmd_Response_type_support_symbol_names_t _ShootCmd_Response_message_typesupport_symbol_names = {
  {
    STRINGIFY(ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, roborts_msgs, srv, ShootCmd_Response)),
    STRINGIFY(ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, roborts_msgs, srv, ShootCmd_Response)),
  }
};

typedef struct _ShootCmd_Response_type_support_data_t
{
  void * data[2];
} _ShootCmd_Response_type_support_data_t;

static _ShootCmd_Response_type_support_data_t _ShootCmd_Response_message_typesupport_data = {
  {
    0,  // will store the shared library later
    0,  // will store the shared library later
  }
};

static const type_support_map_t _ShootCmd_Response_message_typesupport_map = {
  2,
  "roborts_msgs",
  &_ShootCmd_Response_message_typesupport_ids.typesupport_identifier[0],
  &_ShootCmd_Response_message_typesupport_symbol_names.symbol_name[0],
  &_ShootCmd_Response_message_typesupport_data.data[0],
};

static const rosidl_message_type_support_t ShootCmd_Response_message_type_support_handle = {
  ::rosidl_typesupport_cpp::typesupport_identifier,
  reinterpret_cast<const type_support_map_t *>(&_ShootCmd_Response_message_typesupport_map),
  ::rosidl_typesupport_cpp::get_message_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_cpp

}  // namespace srv

}  // namespace roborts_msgs

namespace rosidl_typesupport_cpp
{

template<>
ROSIDL_TYPESUPPORT_CPP_PUBLIC
const rosidl_message_type_support_t *
get_message_type_support_handle<roborts_msgs::srv::ShootCmd_Response>()
{
  return &::roborts_msgs::srv::rosidl_typesupport_cpp::ShootCmd_Response_message_type_support_handle;
}

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_CPP_PUBLIC
const rosidl_message_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__MESSAGE_SYMBOL_NAME(rosidl_typesupport_cpp, roborts_msgs, srv, ShootCmd_Response)() {
  return get_message_type_support_handle<roborts_msgs::srv::ShootCmd_Response>();
}

#ifdef __cplusplus
}
#endif
}  // namespace rosidl_typesupport_cpp

// already included above
// #include "cstddef"
#include "rosidl_runtime_c/service_type_support_struct.h"
// already included above
// #include "roborts_msgs/srv/detail/shoot_cmd__struct.hpp"
// already included above
// #include "rosidl_typesupport_cpp/identifier.hpp"
#include "rosidl_typesupport_cpp/service_type_support.hpp"
// already included above
// #include "rosidl_typesupport_c/type_support_map.h"
#include "rosidl_typesupport_cpp/service_type_support_dispatch.hpp"
// already included above
// #include "rosidl_typesupport_cpp/visibility_control.h"
// already included above
// #include "rosidl_typesupport_interface/macros.h"

namespace roborts_msgs
{

namespace srv
{

namespace rosidl_typesupport_cpp
{

typedef struct _ShootCmd_type_support_ids_t
{
  const char * typesupport_identifier[2];
} _ShootCmd_type_support_ids_t;

static const _ShootCmd_type_support_ids_t _ShootCmd_service_typesupport_ids = {
  {
    "rosidl_typesupport_fastrtps_cpp",  // ::rosidl_typesupport_fastrtps_cpp::typesupport_identifier,
    "rosidl_typesupport_introspection_cpp",  // ::rosidl_typesupport_introspection_cpp::typesupport_identifier,
  }
};

typedef struct _ShootCmd_type_support_symbol_names_t
{
  const char * symbol_name[2];
} _ShootCmd_type_support_symbol_names_t;

#define STRINGIFY_(s) #s
#define STRINGIFY(s) STRINGIFY_(s)

static const _ShootCmd_type_support_symbol_names_t _ShootCmd_service_typesupport_symbol_names = {
  {
    STRINGIFY(ROSIDL_TYPESUPPORT_INTERFACE__SERVICE_SYMBOL_NAME(rosidl_typesupport_fastrtps_cpp, roborts_msgs, srv, ShootCmd)),
    STRINGIFY(ROSIDL_TYPESUPPORT_INTERFACE__SERVICE_SYMBOL_NAME(rosidl_typesupport_introspection_cpp, roborts_msgs, srv, ShootCmd)),
  }
};

typedef struct _ShootCmd_type_support_data_t
{
  void * data[2];
} _ShootCmd_type_support_data_t;

static _ShootCmd_type_support_data_t _ShootCmd_service_typesupport_data = {
  {
    0,  // will store the shared library later
    0,  // will store the shared library later
  }
};

static const type_support_map_t _ShootCmd_service_typesupport_map = {
  2,
  "roborts_msgs",
  &_ShootCmd_service_typesupport_ids.typesupport_identifier[0],
  &_ShootCmd_service_typesupport_symbol_names.symbol_name[0],
  &_ShootCmd_service_typesupport_data.data[0],
};

static const rosidl_service_type_support_t ShootCmd_service_type_support_handle = {
  ::rosidl_typesupport_cpp::typesupport_identifier,
  reinterpret_cast<const type_support_map_t *>(&_ShootCmd_service_typesupport_map),
  ::rosidl_typesupport_cpp::get_service_typesupport_handle_function,
};

}  // namespace rosidl_typesupport_cpp

}  // namespace srv

}  // namespace roborts_msgs

namespace rosidl_typesupport_cpp
{

template<>
ROSIDL_TYPESUPPORT_CPP_PUBLIC
const rosidl_service_type_support_t *
get_service_type_support_handle<roborts_msgs::srv::ShootCmd>()
{
  return &::roborts_msgs::srv::rosidl_typesupport_cpp::ShootCmd_service_type_support_handle;
}

}  // namespace rosidl_typesupport_cpp

#ifdef __cplusplus
extern "C"
{
#endif

ROSIDL_TYPESUPPORT_CPP_PUBLIC
const rosidl_service_type_support_t *
ROSIDL_TYPESUPPORT_INTERFACE__SERVICE_SYMBOL_NAME(rosidl_typesupport_cpp, roborts_msgs, srv, ShootCmd)() {
  return ::rosidl_typesupport_cpp::get_service_type_support_handle<roborts_msgs::srv::ShootCmd>();
}

#ifdef __cplusplus
}
#endif
