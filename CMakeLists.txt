cmake_minimum_required(VERSION 3.24)
project(icefall_autonomy LANGUAGES CXX)

# Strict C++20 with no compiler extensions, so the code builds the same on any compiler.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Lets editors (VS Code, clangd) see the exact compile flags.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Debug by default: we want readable stack traces more than speed.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

# AddressSanitizer is on for the whole build, GoogleTest included,
# because mixing instrumented and uninstrumented code can hide bugs.
option(ICEFALL_ENABLE_ASAN "Build everything with AddressSanitizer" ON)
if(ICEFALL_ENABLE_ASAN)
  add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address)
endif()

# Warnings are errors only on our own targets, not on GoogleTest's code.
set(ICEFALL_WARNINGS -Wall -Wextra -Werror)

# --- GoogleTest: pinned to one release so every build uses the same version ---
include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# --- Engine code: one library, shared by the tests and (later) the simulator ---
add_library(icefall_core STATIC
  src/local_position.cpp
  src/simple_drone.cpp
)
# PUBLIC: anything that links icefall_core can also #include "icefall/...".
target_include_directories(icefall_core PUBLIC include)
target_compile_options(icefall_core PRIVATE ${ICEFALL_WARNINGS})

# --- Tests ---
enable_testing()

add_executable(icefall_tests
  tests/test_toolchain.cpp
  tests/test_local_position.cpp
  tests/test_config.cpp
  tests/test_simple_drone.cpp
)
target_compile_options(icefall_tests PRIVATE ${ICEFALL_WARNINGS})
target_link_libraries(icefall_tests PRIVATE icefall_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(icefall_tests)
