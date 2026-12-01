cmake_minimum_required(VERSION 3.22)
project(armor_detector)

## Use C++14
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

## By adding -Wall and -Werror, the compiler does not ignore warnings anymore,
## enforcing cleaner code.
add_definitions(-Wall -Werror)
add_definitions(-O3)


## Export compile commands for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#######################
## Find dependencies ##
#######################

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR}/cmake_modules)
set(EXTERNAL_INCLUDE_DIRS ${G2O_INCLUDE_DIR})
set(EXTERNAL_LIBS ${G2O_LIBRARIES})

find_package(ament_cmake_auto REQUIRED)
find_package(OpenCV REQUIRED)
find_package(TBB REQUIRED COMPONENTS tbb)
find_package(g2o CONFIG QUIET)
if(TARGET g2o::core)
  set(ARMOR_G2O_LIBRARIES
    g2o::core g2o::stuff g2o::solver_csparse
    g2o::types_sba g2o::types_slam3d g2o::solver_dense)
else()
  find_package(G2O REQUIRED)
  set(ARMOR_G2O_LIBRARIES
    g2o_core g2o_stuff g2o_solver_csparse
    g2o_types_sba g2o_types_slam3d g2o_solver_dense)
endif()
find_package(fmt REQUIRED)
find_package(Sophus REQUIRED)
ament_auto_find_build_dependencies()

###########
## Build ##
###########

ament_auto_add_library(${PROJECT_NAME} SHARED
  DIRECTORY src
)

target_include_directories(${PROJECT_NAME} PUBLIC
${OpenCV_INCLUDE_DIRS}
${G2O_INCLUDE_DIRS}
${Sophus_INCLUDE_DIRS}
${EIGEN3_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME}
${OpenCV_LIBS}
${ARMOR_G2O_LIBRARIES}
Sophus::Sophus
fmt::fmt
tbb
)


rclcpp_components_register_node(${PROJECT_NAME}
  PLUGIN fyt::auto_aim::ArmorDetectorNode
  EXECUTABLE armor_detector_node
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
    ament_cmake_lint_cmake
  )
  # Analyze C++ headers and GoogleTest macros using their actual language/model.
  list(APPEND AMENT_LINT_AUTO_EXCLUDE ament_cmake_cppcheck)
  find_package(ament_cmake_cppcheck REQUIRED)
  ament_cppcheck(LANGUAGE "c++" LIBRARIES googletest
    INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/include" "${CMAKE_CURRENT_SOURCE_DIR}/src"
    EXCLUDE ${AMENT_LINT_AUTO_FILE_EXCLUDE})
  ament_lint_auto_find_test_dependencies()

  find_package(ament_cmake_gtest)
  ament_add_gtest(test_detector test/test_detector.cpp)
  target_link_libraries(test_detector ${PROJECT_NAME})
  ament_add_gtest(test_angle_rescue test/test_angle_rescue.cpp)
  target_link_libraries(test_angle_rescue ${PROJECT_NAME})
  ament_add_gtest(test_pose_estimator test/test_pose_estimator.cpp)
  target_link_libraries(test_pose_estimator ${PROJECT_NAME})
  ament_add_gtest(test_digit_geometry test/test_digit_geometry.cpp)
  target_link_libraries(test_digit_geometry ${PROJECT_NAME})
  ament_add_gtest(test_template_matcher test/test_template_matcher.cpp)
  target_link_libraries(test_template_matcher ${PROJECT_NAME})
  ament_add_gtest(test_digit_tracker test/test_digit_tracker.cpp)
  target_link_libraries(test_digit_tracker ${PROJECT_NAME})
  ament_add_gtest(test_preview_image test/test_preview_image.cpp)
  target_link_libraries(test_preview_image ${PROJECT_NAME})
  ament_add_gtest(test_single_target_selector test/test_single_target_selector.cpp)
  target_link_libraries(test_single_target_selector ${PROJECT_NAME})
  ament_add_gtest(test_multi_target_selector test/test_multi_target_selector.cpp)
  target_link_libraries(test_multi_target_selector ${PROJECT_NAME})
  ament_add_gtest(test_latest_frame_worker test/test_latest_frame_worker.cpp TIMEOUT 15)
  target_link_libraries(test_latest_frame_worker ${PROJECT_NAME})
  ament_add_gtest(test_stage_timings test/test_stage_timings.cpp)
  target_link_libraries(test_stage_timings ${PROJECT_NAME})
  # 手动离线帧回放基线；未设置 AIM_REPLAY_DIR 时自行跳过，不影响常规 CTest。
  ament_add_gtest(test_offline_frames test/test_offline_frames.cpp TIMEOUT 120)
  target_link_libraries(test_offline_frames ${PROJECT_NAME})
  ament_add_gtest(test_corner_gate test/test_corner_gate.cpp)
  target_link_libraries(test_corner_gate ${PROJECT_NAME})
  ament_add_gtest(test_pose_continuity test/test_pose_continuity.cpp)
  target_link_libraries(test_pose_continuity ${PROJECT_NAME})
  ament_add_gtest(test_preview_skipped test/test_preview_skipped.cpp)
  target_link_libraries(test_preview_skipped ${PROJECT_NAME})
  ament_add_gtest(test_corner_stabilizer test/test_corner_stabilizer.cpp)
  target_link_libraries(test_corner_stabilizer ${PROJECT_NAME})

endif()

#############
## Install ##
#############

# Training masks and intermediate exports are source-side tooling, not runtime
# resources. Installing mutable sample files creates stale overlay links when a
# rejected sample is removed from the dataset.
install(FILES
  model/label.txt
  model/label_led.txt
  model/lenet.onnx
  model/lenet_led.onnx
  model/mlp.onnx
  model/led_training_report.json
  DESTINATION share/${PROJECT_NAME}/model
)

ament_auto_package(INSTALL_TO_SHARE docs)
