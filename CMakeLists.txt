cmake_minimum_required(VERSION 3.20)

project(MathGroup
        VERSION 1.2.0
        DESCRIPTION "Basic C++ tools for abstract mathematical groups"
        LANGUAGES CXX)

option(MATHGROUP_BUILD_TESTS "Build unit tests" ON)
option(MATHGROUP_BUILD_EXAMPLES "Build examples" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(MathGroup)
add_library(MathGroup::MathGroup ALIAS MathGroup)

target_sources(MathGroup
        PRIVATE
        src/group.cpp)

target_include_directories(MathGroup
        PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

target_compile_features(MathGroup PUBLIC cxx_std_17)

# ------- Installation + package config (so other CMake projects can fetch/find it) -------
install(TARGETS MathGroup
        EXPORT MathGroupTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT MathGroupTargets
        NAMESPACE MathGroup::
        FILE MathGroupTargets.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MathGroup)

configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/MathGroupConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/MathGroupConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MathGroup)

write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/MathGroupConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion)

install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/MathGroupConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/MathGroupConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MathGroup)

# ------- Examples -------
if (MATHGROUP_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif ()

# ------- Tests (GoogleTest) -------
if (MATHGROUP_BUILD_TESTS)
    include(CTest)
    if (BUILD_TESTING)
        add_subdirectory(tests)
    endif ()
endif ()


