#----------------------------------------------------------------
# Generated CMake target import file.
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "MathGroup::MathGroup" for configuration ""
set_property(TARGET MathGroup::MathGroup APPEND PROPERTY IMPORTED_CONFIGURATIONS NOCONFIG)
set_target_properties(MathGroup::MathGroup PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_NOCONFIG "CXX"
  IMPORTED_LOCATION_NOCONFIG "${_IMPORT_PREFIX}/lib/libMathGroup.a"
  )

list(APPEND _cmake_import_check_targets MathGroup::MathGroup )
list(APPEND _cmake_import_check_files_for_MathGroup::MathGroup "${_IMPORT_PREFIX}/lib/libMathGroup.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
