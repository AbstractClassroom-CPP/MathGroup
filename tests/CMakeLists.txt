include(FetchContent)

# Silence CMake dev warning about URL download extract timestamps (CMP0135)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)
# For Windows: prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(mathgroup_tests
        group_test.cpp)

target_link_libraries(mathgroup_tests
        PRIVATE
        MathGroup::MathGroup
        GTest::gtest_main)

enable_testing()
include(GoogleTest)
gtest_discover_tests(mathgroup_tests)


