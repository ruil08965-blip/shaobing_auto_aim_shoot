#----------------------------------------------------------------
# Generated CMake target import file for configuration "Release".
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "rm_utils::fytlogger" for configuration "Release"
set_property(TARGET rm_utils::fytlogger APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(rm_utils::fytlogger PROPERTIES
  IMPORTED_LOCATION_RELEASE "${_IMPORT_PREFIX}/lib/libfytlogger.so"
  IMPORTED_SONAME_RELEASE "libfytlogger.so"
  )

list(APPEND _IMPORT_CHECK_TARGETS rm_utils::fytlogger )
list(APPEND _IMPORT_CHECK_FILES_FOR_rm_utils::fytlogger "${_IMPORT_PREFIX}/lib/libfytlogger.so" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
