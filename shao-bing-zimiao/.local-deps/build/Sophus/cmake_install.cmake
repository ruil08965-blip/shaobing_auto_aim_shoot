# Install script for directory: /home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus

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
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/sophus/cmake/SophusTargets.cmake")
    file(DIFFERENT EXPORT_FILE_CHANGED FILES
         "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/sophus/cmake/SophusTargets.cmake"
         "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/build/Sophus/CMakeFiles/Export/share/sophus/cmake/SophusTargets.cmake")
    if(EXPORT_FILE_CHANGED)
      file(GLOB OLD_CONFIG_FILES "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/sophus/cmake/SophusTargets-*.cmake")
      if(OLD_CONFIG_FILES)
        message(STATUS "Old export file \"$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/sophus/cmake/SophusTargets.cmake\" will be replaced.  Removing files [${OLD_CONFIG_FILES}].")
        file(REMOVE ${OLD_CONFIG_FILES})
      endif()
    endif()
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/sophus/cmake" TYPE FILE FILES "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/build/Sophus/CMakeFiles/Export/share/sophus/cmake/SophusTargets.cmake")
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/sophus/cmake" TYPE FILE FILES
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/build/Sophus/SophusConfig.cmake"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/build/Sophus/SophusConfigVersion.cmake"
    )
endif()

if("x${CMAKE_INSTALL_COMPONENT}x" STREQUAL "xUnspecifiedx" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/sophus" TYPE FILE FILES
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/average.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/cartesian.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/ceres_local_parameterization.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/ceres_manifold.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/ceres_typetraits.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/common.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/geometry.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/interpolate.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/interpolate_details.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/num_diff.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/rotation_matrix.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/rxso2.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/rxso3.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/se2.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/se3.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/sim2.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/sim3.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/sim_details.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/so2.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/so3.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/spline.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/types.hpp"
    "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/src/Sophus/sophus/velocities.hpp"
    )
endif()

if(CMAKE_INSTALL_COMPONENT)
  set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
file(WRITE "/home/z/桌面/shaobing/shao-bing-zimiao/.local-deps/build/Sophus/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
