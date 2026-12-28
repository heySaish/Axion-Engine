# Third-party dependencies and licenses

Axion Engine itself is Apache-2.0 (see `LICENSE`). Every redistributed
dependency is pinned below; transitive AndroidX artifacts are resolved by
Gradle from the exact direct dependencies listed and recorded in the
Gradle lock/verification output at build time.

## Direct dependencies

| Dependency | Version / commit | License | Used for | Source |
|---|---|---|---|---|
| GLM (g-truc/glm) | 1.0.3, commit `8d1fd52e5ab5590e2c81768ace50c72bae28f2ed` | MIT (see upstream `copying.txt`) | math types/matrices (`axion::math` wraps it) | https://github.com/g-truc/glm |
| AndroidX Games Activity (`androidx.games:games-activity`) | 2.0.2, AAR SHA-256 `fa80a639…dba536d` | Apache-2.0 | GameActivity Java class (Gradle packaging) + native sources incl. `android_native_app_glue` (compiled by CMake, `cmake/AxionGameActivity.cmake`) | https://dl.google.com/dl/android/maven2/androidx/games/games-activity/2.0.2/ |
| AndroidX AppCompat (`androidx.appcompat:appcompat`) | 1.7.0 | Apache-2.0 | `GameActivity` extends `AppCompatActivity`; games-activity's POM declares no deps, so this is declared explicitly | https://dl.google.com/dl/android/maven2/androidx/appcompat/appcompat/1.7.0/ |

GLM is fetched by CMake `FetchContent` at the pinned commit
(`cmake/AxionDependencies.cmake`); its license text ships in the fetched
tree. GameActivity's AAR is fetched twice from the same pin — by CMake
(hash-verified with `file(DOWNLOAD … EXPECTED_HASH …)`, native sources
compiled as `axion_game_activity`) and by Gradle/Maven (Java classes for
the APK). The AAR contains its notices. Neither is vendored into this
repository, and Gradle never compiles C++ (no Prefab/externalNativeBuild).

## Build-time only (not redistributed in the APK beyond their outputs)

- Android Gradle Plugin 8.5.2, Gradle 8.7 (wrapper), Android SDK
  platform 34 / build-tools 34.0.0 / NDK 28.2.13676358 / CMake 3.22.1 —
  see `docs/BUILDING.md` for the pinned table.
- GitHub Actions: `actions/checkout`, `actions/setup-java`,
  `actions/upload-artifact`, `actions/cache` (CI only).

## Updating a pin

Change exactly one pin, rebuild host tests + APK, re-run the device
checklist in `docs/BUILDING.md`, and update this file in the same commit.
Never float on `latest`.
