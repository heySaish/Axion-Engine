#!/usr/bin/env bash
# Full Android build, native-first:
#   1. CMake + NDK build libaxion_prototype.so  (scripts/build_android_native.sh)
#   2. Gradle packages the APK (manifest/resources/Java/prebuilt .so only)
# Gradle never compiles C++ in this project layout.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

if [[ ! -x android/gradlew ]]; then
  echo "error: android/gradlew missing. The Gradle wrapper is committed;" >&2
  echo "       if it is absent your checkout is incomplete." >&2
  exit 1
fi

"$REPO_ROOT/scripts/build_android_native.sh"

echo ">> Gradle packaging only (assembleDebug)"
(cd android && ./gradlew --no-daemon :app:assembleDebug)

apk="android/app/build/outputs/apk/debug/app-debug.apk"
if [[ ! -f "$apk" ]]; then
  echo "error: expected APK missing at $apk" >&2
  exit 1
fi
echo ">> Debug APK built: $apk"
echo ">> Native library:  build/android/package/arm64-v8a/libaxion_prototype.so"
