add_library(axion_prototype SHARED
  main.cpp
)
target_compile_features(axion_prototype PRIVATE cxx_std_20)
# JNI-free: GameActivity's glue calls android_main directly.
# The library name must match AndroidManifest's android.app.lib_name and
# AxionActivity's System.loadLibrary("axion_prototype").
target_link_libraries(axion_prototype PRIVATE
  axion::platform
  axion::renderer
  axion::core
)

# Native-first packaging contract: CMake places the .so at
# <build>/package/<ABI>/libaxion_prototype.so, which Gradle's jniLibs
# source set points at (android/app/build.gradle). Gradle only packages
# this file; it never builds it.
if(ANDROID AND DEFINED ANDROID_ABI)
  set_target_properties(axion_prototype PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/package/${ANDROID_ABI}")
endif()
