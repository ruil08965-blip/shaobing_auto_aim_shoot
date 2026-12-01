# Install script for directory: /home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/install")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Install shared libraries without execute permission?
if(NOT DEFINED CMAKE_INSTALL_SO_NO_EXE)
  set(CMAKE_INSTALL_SO_NO_EXE "1")
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set default install directory permissions.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/usr/bin/objdump")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/g2o/autodiff" TYPE FILE FILES
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/array_selector.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/autodiff.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/disable_warnings.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/eigen.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/fixed_array.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/integer_sequence_algorithm.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/jet.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/memory.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/parameter_dims.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/reenable_warnings.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/types.h"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/variadic_evaluate.h"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/g2o/autodiff" TYPE FILE FILES "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/g2o/g2o/autodiff/LICENSE")
endif()

