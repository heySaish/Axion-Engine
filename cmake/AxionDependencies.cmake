# Pinned third-party dependencies. One place to audit versions; see
# THIRD_PARTY.md for licenses and rationale. Never float on a branch/latest.

include(FetchContent)

# --- GLM 1.0.3 -------------------------------------------------------------
# Commit 8d1fd52e5ab5590e2c81768ace50c72bae28f2ed (tag 1.0.3). MIT license.
# Header-only; GLM_TEST_ENABLE=OFF keeps its own tests out of our build.
set(GLM_TEST_ENABLE OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  glm
  GIT_REPOSITORY https://github.com/g-truc/glm.git
  GIT_TAG        8d1fd52e5ab5590e2c81768ace50c72bae28f2ed
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(glm)

# GameActivity (androidx.games:games-activity:2.0.2, Android only) is
# fetched and compiled by cmake/AxionGameActivity.cmake — CMake owns the
# native build end-to-end. Gradle consumes the same AAR version for Java
# packaging only; it never compiles C++ (no externalNativeBuild, no Prefab).
# Keep both pins in sync (see AxionGameActivity.cmake header).
