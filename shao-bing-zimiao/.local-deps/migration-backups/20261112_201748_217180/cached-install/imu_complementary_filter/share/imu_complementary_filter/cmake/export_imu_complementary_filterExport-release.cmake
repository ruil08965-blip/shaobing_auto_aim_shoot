#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "imu_complementary_filter::complementary_filter" for configuration "Release"
set_property(TARGET imu_complementary_filter::complementary_filter APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(imu_complementary_filter::complementary_filter PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libcomplementary_filter.so"
  IMPORTED_SONAME_RELEASE "libcomplementary_filter.so"
  )

list(APPEND _IMPORT_CHECK_TARGETS imu_complementary_filter::complementary_filter )
list(APPEND _IMPORT_CHECK_FILES_FOR_imu_complementary_filter::complementary_filter "${_IMPORT_PREFIX}/lib/libcomplementary_filter.so" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
