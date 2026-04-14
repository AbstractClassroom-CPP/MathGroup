# MathGroup
Basic CPP tools for abstract mathematical group

## Layout

```
include/    # public headers
src/        # library sources
examples/   # small executables using the library
tests/      # GoogleTest unit tests
```

## Build (local)

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Install (so other projects can `find_package`)

```sh
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=./install
cmake --build build -j
cmake --install build
```

Then in another CMake project:

```cmake
find_package(MathGroup CONFIG REQUIRED)
target_link_libraries(your_target PRIVATE MathGroup::MathGroup)
```

## Use via FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(MathGroup
  GIT_REPOSITORY https://github.com/AbstractClassroom-CPP/MathGroup
  GIT_TAG        v0.2.0
)
FetchContent_MakeAvailable(MathGroup)

target_link_libraries(your_target PRIVATE MathGroup::MathGroup)
```

