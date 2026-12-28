# Building Axion Engine

## Build ownership (read this first)

Axion is **native-first**:

1. **CMake owns the C++ engine build** — targets, C++20, pinned GLM fetch,
   GameActivity native sources (`cmake/AxionGameActivity.cmake`), EGL/GLES
   linkage, and the output contract
   `build/android/package/arm64-v8a/libaxion_prototype.so`.
2. **The Android NDK compiles the native libraries**, driven by a standalone
   CMake configure with `$NDK/build/cmake/android.toolchain.cmake`
   (`scripts/build_android_native.sh`). No Gradle involvement.
3. **Gradle only packages the Android application** — manifest (`arm64-v8a`,
   `minSdk 26`, `targetSdk 34`), resources, the Java `GameActivity` class,
   and the prebuilt `.so`. `android/app/build.gradle` has no
   `externalNativeBuild` and no Prefab; a `preBuild` check
   (`verifyAxionNativeLibrary`) fails packaging if the CMake `.so` missing,
   instead of silently shipping an APK without native code.

## Pinned versions

| Component | Pin |
|---|---|
| C++ | 20 |
| CMake | ≥ 3.22.1 (SDK package `cmake;3.22.1` preferred by the native script, else PATH) |
| JDK | 17 (CI; local 17+ works) |
| Gradle (wrapper) | 8.7 (`distributionSha256Sum` pinned in `gradle-wrapper.properties`) |
| Android Gradle Plugin | 8.5.2 |
| compileSdk / targetSdk / minSdk | 34 / 34 / 26 |
| Build-tools | 34.0.0 |
| NDK | 28.2.13676358 (16 KB page-size default for aarch64; the prototype also passes `-Wl,-z,max-page-size=16384` explicitly) |
| ABI | `arm64-v8a` only (M1 scope) |
| GLM | 1.0.3 @ `8d1fd52e5ab5590e2c81768ace50c72bae28f2ed` |
| GameActivity | 2.0.2 (AAR SHA-256 pinned in `cmake/AxionGameActivity.cmake`) |
| AppCompat | 1.7.0 |

## Environment variables (no machine paths in the repo)

| Variable | Meaning |
|---|---|
| `ANDROID_SDK_ROOT` (or `ANDROID_HOME`) | Android SDK location (preferred) |
| `ANDROID_NDK_ROOT` / `ANDROID_NDK_HOME` | NDK location (else `$ANDROID_SDK_ROOT/ndk/28.2.13676358`) |
| `AXION_CMAKE` | Explicit CMake binary (else SDK CMake 3.22.1, else `cmake` on PATH) |
| `ANDROID_ABI` | Must be `arm64-v8a` in M1 |
| `AXION_NDK_VERSION`, `AXION_PLATFORM_API`, `AXION_BUILD_TOOLS`, `AXION_CMAKE_VERSION` | Override install-script pins (advanced) |

Fallback only: `android/local.properties` may contain `sdk.dir=<your sdk>`.
It is **gitignored and machine-local — never commit it**, and no tracked file
contains any SDK path. Prefer the env vars above (set by
`scripts/install_android_sdk.sh` output, CI, and Colab instructions below).

## Host build + tests (no Android SDK needed)

```bash
scripts/build_host.sh
# equivalent manual: cmake -S . -B build/host -DAXION_BUILD_TESTS=ON
#                    cmake --build build/host && ctest --test-dir build/host
```

## Android build (local machine)

```bash
# 1. One-time: install pinned SDK/NDK into $ANDROID_SDK_ROOT (default ~/Android/Sdk)
scripts/install_android_sdk.sh
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"          # adjust to your install
export ANDROID_NDK_ROOT="$ANDROID_SDK_ROOT/ndk/28.2.13676358"

# 2. Native-first full build (CMake/NDK compile, then Gradle packaging)
scripts/build_android.sh

# outputs:
#   build/android/package/arm64-v8a/libaxion_prototype.so   (CMake/NDK)
#   android/app/build/outputs/apk/debug/app-debug.apk       (Gradle packaging)
```

Native-only rebuild (e.g. while iterating on C++):

```bash
scripts/build_android_native.sh   # then re-run Gradle packaging when ready:
(cd android && ./gradlew --no-daemon :app:assembleDebug)
```

## Colab CLI build procedure

Colab filesystems are ephemeral: every fresh runtime starts clean. GitHub is
the source of truth — clone fresh, install the pinned SDK, build, download
the APK. Nothing below assumes a persistent disk.

In a Colab **terminal** session run (in a notebook cell, prefix each line
with `!`):

```bash
git clone https://github.com/heySaish/Axion-Engine.git
cd Axion-Engine
sudo apt-get update && sudo apt-get install -y openjdk-17-jdk unzip curl   # if java missing
java -version   # needs 17+

export ANDROID_SDK_ROOT="$HOME/android-sdk"
scripts/install_android_sdk.sh
export ANDROID_NDK_ROOT="$ANDROID_SDK_ROOT/ndk/28.2.13676358"

scripts/build_android.sh
ls -lh android/app/build/outputs/apk/debug/app-debug.apk
```

Retrieving the APK: in an interactive notebook use
`from google.colab import files; files.download("android/app/build/outputs/apk/debug/app-debug.apk")`;
from a CLI-driven runtime, copy the artifact out with whatever mechanism the
runtime provides (or push it to a GitHub release/artifact — do not commit
APKs to the repo; `*.apk` is gitignored).

## CI (GitHub Actions)

- `host-tests.yml` — `scripts/build_host.sh` on `ubuntu-24.04`.
- `android.yml` — JDK 17 → `scripts/install_android_sdk.sh` (cached SDK) →
  `scripts/build_android.sh` (native-first: CMake/NDK first, Gradle
  packaging second) → debug APK uploaded as a workflow artifact
  (`axion-prototype-debug-apk`, 14 days). Workflow YAML sets
  `ANDROID_SDK_ROOT` to a runner-temp path at runtime; no SDK path is
  committed anywhere.

## Manual on-device checklist (not automated in CI)

There is no emulator/device render test in CI — this checklist is the M1
gate (`ROADMAP.md`):

```bash
adb install -r android/app/build/outputs/apk/debug/app-debug.apk
adb logcat -s AxionPlatform:* AxionGL:* AxionEGL:* AxionRenderer:* AxionShader:* AxionMesh:* AxionAssets:*
adb shell am start -n com.axionengine.prototype/.AxionActivity
```

Verify: app launches landscape, rotating triangle visible on the configured
clear color, logcat shows EGL ES3 context + shader link + asset probe,
rotate/resize keeps rendering, Home → relaunch resumes, touch-drag spins the
triangle, no fatal GL/EGL errors after backgrounding.

## Verifying native compatibility (JNI + 16 KB + debuggable)

After any NDK/GameActivity/CMake change, verify the built artifacts — do not
assume linker flags worked:

```bash
NDK_BIN="$ANDROID_NDK_ROOT/toolchains/llvm/prebuilt/linux-x86_64/bin"
# JNI entry point exported (missing => UnsatisfiedLinkError at launch):
"$NDK_BIN/llvm-nm" -D build/android/package/arm64-v8a/libaxion_prototype.so \
  | grep Java_com_google_androidgamesdk_GameActivity_initializeNativeCode
# 16 KB pages: every LOAD segment must show Align 0x4000:
"$NDK_BIN/llvm-readelf" -lW build/android/package/arm64-v8a/libaxion_prototype.so | grep LOAD
# debuggable: debug APK => android:debuggable ... 0xffffffff (true),
# release APK => attribute absent (false; explicit debuggable false):
"$ANDROID_SDK_ROOT/build-tools/34.0.0/aapt" dump xmltree \
  android/app/build/outputs/apk/debug/app-debug.apk AndroidManifest.xml | grep debuggable
"$ANDROID_SDK_ROOT/build-tools/34.0.0/aapt" dump xmltree \
  android/app/build/outputs/apk/release/app-release-unsigned.apk AndroidManifest.xml | grep debuggable
```

GameActivity's native sources are linked as a CMake `OBJECT` library (not a
static archive) precisely so the JNI entry point above cannot be dropped by
archive extraction — see `cmake/AxionGameActivity.cmake`.

## Troubleshooting

- **`verifyAxionNativeLibrary` failed** — Gradle packaging ran before the
  CMake build. Run `scripts/build_android.sh` (it does both, in order).
- **`NDK toolchain not found`** — install the pinned NDK
  (`scripts/install_android_sdk.sh`) or set `ANDROID_NDK_ROOT`.
- **Stale GameActivity/GLM after a pin change** — delete `build/android`
  (CMake caches the hash-verified AAR and GLM under `build/.../_deps`).
- **“Unable to strip … libaxion_prototype.so”** during packaging — AGP
  warning only; the unstripped debug `.so` is packaged as-is.
