cmake_minimum_required(VERSION 3.10)
project(armor_solver)

## Use C++14
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

## By adding -Wall and -Werror, the compiler does not ignore warnings anymore,
## enforcing cleaner code.
add_definitions(-Wall -Werror -O3)

## Export compile commands for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#######################
## Find dependencies ##
#######################

find_package(ament_cmake_auto REQUIRED)
ament_auto_find_build_dependencies()

###########
## Build ##
###########

ament_auto_add_library(${PROJECT_NAME} SHARED
  DIRECTORY src
)

rclcpp_components_register_node(${PROJECT_NAME}
  PLUGIN fyt::auto_aim::ArmorSolverNode
  EXECUTABLE ${PROJECT_NAME}_node
)

#############
## Testing ##
#############

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  list(APPEND AMENT_LINT_AUTO_EXCLUDE
    ament_cmake_copyright
    ament_cmake_uncrustify
    ament_cmake_cpplint
  )
  # Analyze C++ headers and GoogleTest macros using their actual language/model.
  list(APPEND AMENT_LINT_AUTO_EXCLUDE ament_cmake_cppcheck)
  find_package(ament_cmake_cppcheck REQUIRED)
  ament_cppcheck(LANGUAGE "c++" LIBRARIES googletest
    INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src"
    EXCLUDE ${AMENT_LINT_AUTO_FILE_EXCLUDE})
  ament_lint_auto_find_test_dependencies()

  find_package(ament_cmake_gtest REQUIRED)
  ament_add_gtest(test_small_armor_input test/test_small_armor_input.cpp TIMEOUT 60)
  target_link_libraries(test_small_armor_input ${PROJECT_NAME})
  ament_add_gtest(test_tracking_recovery test/test_tracking_recovery.cpp TIMEOUT 60)
  target_link_libraries(test_tracking_recovery ${PROJECT_NAME})
  ament_add_gtest(test_nis_gate test/test_nis_gate.cpp TIMEOUT 60)
  target_link_libraries(test_nis_gate ${PROJECT_NAME})
  ament_add_gtest(test_solver_wrap test/test_solver_wrap.cpp TIMEOUT 60)
  target_link_libraries(test_solver_wrap ${PROJECT_NAME})

endif()

#############
## Install ##
#############

ament_auto_package()