# GameActivity native sources, fetched and compiled by CMake (Android only).
#
# Native-first rule: CMake owns the C++ build. Gradle never compiles engine
# code and never generates the native build; it only packages the resulting
# libaxion_prototype.so into the APK (see android/app/build.gradle).
#
# Google ships GameActivity three ways (static prefab lib, prefab sources,
# AAR). The prefab static lib only becomes a CMake package after AGP runs,
# which would make Gradle the gatekeeper of the native build. Instead this
# file downloads the pinned AAR (hash-verified), extracts its prefab
# *sources* module, and compiles those sources as a plain CMake target.
# The Java side of the exact same AAR version is consumed by Gradle for
# APK packaging only. Keep the two version pins in sync:
#   here: 2.0.2 (URL + SHA256 below)
#   android/app/build.gradle: androidx.games:games-activity:2.0.2

if(NOT ANDROID)
  return()
endif()

set(_axion_ga_version "2.0.2")
set(_axion_ga_sha256 "fa80a6392e3f7d7e379bbc1e8bf2b848ac08a6eada1bda82484ddc806dba536d")
set(_axion_ga_url
  "https://dl.google.com/dl/android/maven2/androidx/games/games-activity/${_axion_ga_version}/games-activity-${_axion_ga_version}.aar")
set(_axion_ga_aar "${CMAKE_BINARY_DIR}/_deps/games-activity-${_axion_ga_version}.aar")
set(_axion_ga_dir "${CMAKE_BINARY_DIR}/_deps/games-activity-${_axion_ga_version}")
set(_axion_ga_include
  "${_axion_ga_dir}/prefab/modules/game-activity/include")

if(NOT EXISTS "${_axion_ga_include}/game-activity/GameActivity.cpp")
  message(STATUS "Axion: fetching GameActivity ${_axion_ga_version} AAR (pinned, hash-verified)")
  file(DOWNLOAD "${_axion_ga_url}" "${_axion_ga_aar}"
       EXPECTED_HASH "SHA256=${_axion_ga_sha256}"
       STATUS _axion_ga_status)
  if(NOT _axion_ga_status EQUAL 0)
    message(FATAL_ERROR "Axion: GameActivity AAR download failed: ${_axion_ga_status}")
  endif()
  file(ARCHIVE_EXTRACT INPUT "${_axion_ga_aar}" DESTINATION "${_axion_ga_dir}")
endif()

foreach(_axion_ga_src IN ITEMS
    "game-activity/GameActivity.cpp"
    "game-activity/GameActivityEvents.cpp"
    "game-activity/native_app_glue/android_native_app_glue.c"
    "game-text-input/gametextinput.cpp")
  if(NOT EXISTS "${_axion_ga_include}/${_axion_ga_src}")
    message(FATAL_ERROR "Axion: expected GameActivity source missing: ${_axion_ga_src} "
                        "(AAR layout changed? pin update required)")
  endif()
endforeach()

# OBJECT library, deliberately NOT STATIC: GameActivity.cpp defines the
# JNI entry point Java_com_google_androidgamesdk_GameActivity_initializeNativeCode
# (called by name from Java via dlsym-style JNI lookup). No C++ object in
# Axion references any symbol from GameActivity.cpp.o — the glue/events
# objects only need GameActivityMotionEvent_destroy — so a STATIC archive
# member would be dropped by archive extraction at link time, producing a
# .so that loads fine but throws UnsatisfiedLinkError on the first native
# call. An OBJECT library's files are linked directly into the consumer,
# guaranteeing the JNI entry points (and the RegisterNatives table they
# install for every other GameActivity native method) are present.
add_library(axion_game_activity OBJECT
  "${_axion_ga_include}/game-activity/GameActivity.cpp"
  "${_axion_ga_include}/game-activity/GameActivityEvents.cpp"
  "${_axion_ga_include}/game-activity/native_app_glue/android_native_app_glue.c"
  "${_axion_ga_include}/game-text-input/gametextinput.cpp"
)
target_include_directories(axion_game_activity PUBLIC "${_axion_ga_include}")
# Upstream sources are built as C++17, their tested configuration,
# independent of Axion's C++20 setting for first-party code.
target_compile_features(axion_game_activity PRIVATE cxx_std_17)
target_link_libraries(axion_game_activity PUBLIC android log)
