# Prototype game logic: platform-independent C++ (terrain generation and
# scene state). Built on host too so tests/ can link it; contains no GL
# calls — rendering goes through axion::renderer public API only.
add_library(axion_prototype_logic STATIC
  Terrain.cpp
  TerrainScene.cpp
  Vehicle.cpp
)
add_library(axion::prototype_logic ALIAS axion_prototype_logic)
target_include_directories(axion_prototype_logic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(axion_prototype_logic PUBLIC cxx_std_20)
target_link_libraries(axion_prototype_logic PUBLIC
  axion::platform
  axion::renderer
  axion::core
  axion::math
)

if(ANDROID AND AXION_BUILD_ANDROID_APP)
  add_library(axion_prototype SHARED
    main.cpp
  )
  target_compile_features(axion_prototype PRIVATE cxx_std_20)
  # JNI-free: GameActivity's glue calls android_main directly. The library
  # name must match AndroidManifest's android.app.lib_name and
  # AxionActivity's System.loadLibrary("axion_prototype").
  target_link_libraries(axion_prototype PRIVATE
    axion_prototype_logic
    axion::platform
    axion::renderer
    axion::core
    # Direct link is REQUIRED, not redundant: axion_game_activity is an
    # OBJECT library, and its objects do NOT propagate through the STATIC
    # axion_platform archive into this shared library's link line. Without
    # this direct link GameActivity.cpp.o (the JNI entry point
    # Java_..._initializeNativeCode) is silently absent from the .so.
    axion_game_activity
  )

  # Native-first packaging contract: CMake places the .so at
  # <build>/package/<ABI>/libaxion_prototype.so, which Gradle's jniLibs
  # source set points at (android/app/build.gradle). Gradle only packages
  # this file; it never builds it.
  set_target_properties(axion_prototype PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/package/${ANDROID_ABI}")

  # 16 KB page-size compatibility (Android 15+ devices with 16 KB pages
  # refuse to load .so files whose LOAD segments are only 4 KB aligned).
  # NDK r28 defaults aarch64 to 16 KB pages; the explicit flag keeps the
  # guarantee if the pinned NDK default ever changes. Verified post-link
  # with readelf: every LOAD segment must show Align 0x4000.
  target_link_options(axion_prototype PRIVATE "LINKER:-z,max-page-size=16384")
endif()
