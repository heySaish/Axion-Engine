cmake_minimum_required(VERSION 3.22.1)

# C is enabled because GameActivity's android_native_app_glue is a .c file;
# without it CMake silently drops that source from axion_game_activity.
project(AxionEngine
  VERSION 0.1.0
  DESCRIPTION "Axion Engine - mobile-first native 3D game engine (Android/OpenGL ES 3.0)"
  LANGUAGES C CXX)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(PROJECT_IS_TOP_LEVEL AND NOT ANDROID)
  set(AXION_BUILD_TESTS_DEFAULT ON)
else()
  set(AXION_BUILD_TESTS_DEFAULT OFF)
endif()
option(AXION_BUILD_TESTS "Build Axion host unit tests" ${AXION_BUILD_TESTS_DEFAULT})
option(AXION_BUILD_ANDROID_APP
  "Build the Android prototype app library (requires Android NDK toolchain)" OFF)
option(AXION_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AxionDependencies.cmake)
# CMake (not Gradle) fetches+compiles GameActivity's native sources on
# Android, so the native library builds standalone with the NDK toolchain.
if(ANDROID)
  include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/AxionGameActivity.cmake)
endif()

add_subdirectory(engine/core)
add_subdirectory(engine/math)
add_subdirectory(engine/input)
add_subdirectory(engine/assets)
add_subdirectory(engine/scene)
add_subdirectory(engine/renderer)
add_subdirectory(engine/platform)

# Warnings for first-party targets only (GLM headers excluded via its target).
foreach(axion_target IN ITEMS
    axion_core axion_math axion_input axion_assets axion_scene
    axion_renderer axion_platform)
  if(MSVC)
    target_compile_options(${axion_target} PRIVATE /W4)
  else()
    target_compile_options(${axion_target} PRIVATE -Wall -Wextra -Wpedantic)
    if(AXION_WARNINGS_AS_ERRORS)
      target_compile_options(${axion_target} PRIVATE -Werror)
    endif()
  endif()
endforeach()

if(AXION_BUILD_ANDROID_APP AND NOT ANDROID)
  message(FATAL_ERROR
    "AXION_BUILD_ANDROID_APP requires the Android NDK toolchain "
    "(ANDROID_ABI/ANDROID_PLATFORM). Build the native library first with "
    "scripts/build_android_native.sh (CMake + NDK), then package with "
    "Gradle - see docs/BUILDING.md.")
endif()
# Prototype game logic is host-buildable (tests link it); the shared app
# target inside only activates for Android app builds.
if(AXION_BUILD_ANDROID_APP OR AXION_BUILD_TESTS)
  add_subdirectory(apps/android-prototype/cpp)
endif()

if(AXION_BUILD_TESTS)
  if(ANDROID)
    message(FATAL_ERROR "Host tests cannot be built for Android; configure a host build.")
  endif()
  enable_testing()
  add_subdirectory(tests)
endif()
