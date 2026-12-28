add_library(axion_platform STATIC
  src/PlatformStub.cpp
)
add_library(axion::platform ALIAS axion_platform)
target_include_directories(axion_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_platform PUBLIC cxx_std_20)
# Portable deps are linked unconditionally: AndroidApp.h's HostContext
# references them in its public API on every platform. Android-only
# libraries (android/log/GameActivity) stay in the ANDROID block below.
target_link_libraries(axion_platform PUBLIC
  axion::core
  axion::input
  axion::assets
  axion::renderer
)

if(ANDROID)
  # GameActivity glue + Android asset file system. axion_platform is an
  # empty-but-honest stub on host builds (see PlatformStub.cpp); the real
  # loop exists only where android_app exists.
  target_sources(axion_platform PRIVATE
    src/android/AndroidAssetFileSystem.cpp
    src/android/AndroidApp.cpp
  )
  # axion_game_activity is created by cmake/AxionGameActivity.cmake from
  # the pinned AAR's sources — no Gradle/Prefab involvement (native-first).
  target_link_libraries(axion_platform PUBLIC
    android
    log
    axion_game_activity
  )
endif()
