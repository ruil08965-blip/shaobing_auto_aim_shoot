cmake_minimum_required(VERSION 3.10)
project(pb_rm_simulation)

## Use C++14
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

## By adding -Wall and -Werror, the compiler does not ignore warnings anymore,
## enforcing cleaner code.
add_definitions(-Wall -Werror)

if(CMAKE_EXPORT_COMPILE_COMMANDS)
  set(CMAKE_EXPORT_COMPILE_COMMANDS ${CMAKE_EXPORT_COMPILE_COMMANDS})
endif()

#######################
## Find dependencies ##
#######################

find_package(ament_cmake_auto REQUIRED)
ament_auto_find_build_dependencies()
add_subdirectory(meshes/obstacles/obstacle_plugin)
ament_environment_hooks("${CMAKE_CURRENT_SOURCE_DIR}/env-hooks/gazebo.dsv.in")

###########
## Build ##
###########

# ament_auto_add_library(${PROJECT_NAME} SHARED
#   src/rm_serial_driver.cpp
#   src/crc.cpp
# )

# rclcpp_components_register_node(${PROJECT_NAME}
#   PLUGIN rm_serial_driver::RMSerialDriver
#   EXECUTABLE ${PROJECT_NAME}_node
# )

#############
## Testing ##
#############

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  list(APPEND AMENT_LINT_AUTO_EXCLUDE
    ament_cmake_copyright
    ament_cmake_uncrustify
  )
  ament_lint_auto_find_test_dependencies()
endif()

#############
## Install ##
#############

ament_auto_package(
  INSTALL_TO_SHARE
  launch
  urdf
  world
  rviz
)

# Rebuild plugins for this machine; do not install copied binary artifacts.
install(DIRECTORY meshes DESTINATION share/${PROJECT_NAME}
  PATTERN "*.so" EXCLUDE)
