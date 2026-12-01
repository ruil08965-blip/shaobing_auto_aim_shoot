cmake_minimum_required(VERSION 3.22)
project(auto_aim_deps_smoke LANGUAGES CXX)
find_package(g2o CONFIG REQUIRED)
find_package(Sophus CONFIG REQUIRED)
add_executable(auto_aim_deps_smoke main.cpp)
target_compile_features(auto_aim_deps_smoke PRIVATE cxx_std_17)
target_compile_options(auto_aim_deps_smoke PRIVATE -Wall -Wextra -Werror)
target_link_libraries(auto_aim_deps_smoke PRIVATE
  g2o::core g2o::stuff g2o::solver_csparse g2o::types_sba
  g2o::types_slam3d g2o::solver_dense Sophus::Sophus)
