# generated from rosidl_cmake/cmake/rosidl_cmake_aggregate_target-extras.cmake.in

# Create a convenience aggregate target roborts_msgs::roborts_msgs
# that links all generated interface targets, so downstream packages can use
# a single modern CMake target name instead of ${roborts_msgs_TARGETS}.
if(roborts_msgs_TARGETS AND NOT TARGET roborts_msgs::roborts_msgs)
  add_library(roborts_msgs::roborts_msgs INTERFACE IMPORTED)
  set_target_properties(roborts_msgs::roborts_msgs PROPERTIES
    INTERFACE_LINK_LIBRARIES "${roborts_msgs_TARGETS}")
endif()
