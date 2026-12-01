# generated from rosidl_cmake/cmake/rosidl_cmake_aggregate_target-extras.cmake.in

# Create a convenience aggregate target rm_decision_interfaces::rm_decision_interfaces
# that links all generated interface targets, so downstream packages can use
# a single modern CMake target name instead of ${rm_decision_interfaces_TARGETS}.
if(rm_decision_interfaces_TARGETS AND NOT TARGET rm_decision_interfaces::rm_decision_interfaces)
  add_library(rm_decision_interfaces::rm_decision_interfaces INTERFACE IMPORTED)
  set_target_properties(rm_decision_interfaces::rm_decision_interfaces PROPERTIES
    INTERFACE_LINK_LIBRARIES "${rm_decision_interfaces_TARGETS}")
endif()
