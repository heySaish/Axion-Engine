#!/usr/bin/env bash
# Axion native-first Android build: CMake + NDK compile libaxion_prototype.so.
# Gradle is NOT involved here (it only packages the result — see
# scripts/build_android.sh).
#
# SDK/NDK resolution (first match wins; nothing machine-specific is committed):
#   1. $ANDROID_NDK_ROOT / $ANDROID_NDK_HOME / $ANDROID_SDK_ROOT/ndk/$NDK_VERSION
#   2. sdk.dir from android/local.properties (gitignored, machine-local)
# SDK root: $ANDROID_SDK_ROOT, else $ANDROID_HOME, else sdk.dir above.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

NDK_VERSION="${AXION_NDK_VERSION:-26.3.11579264}"   # pinned; keep in sync with docs/BUILDING.md
ANDROID_ABI_VALUE="${ANDROID_ABI:-arm64-v8a}"       # M1 is arm64-v8a only
ANDROID_PLATFORM_VALUE="${ANDROID_PLATFORM:-android-26}"
BUILD_DIR="${AXION_ANDROID_BUILD_DIR:-build/android}"

sdk_root="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
if [[ -z "$sdk_root" && -f android/local.properties ]]; then
  sdk_root="$(sed -n 's/^sdk\.dir=//p' android/local.properties | head -n1 | tr -d '\r')"
fi
if [[ -z "$sdk_root" ]]; then
  echo "error: no Android SDK found. Set ANDROID_SDK_ROOT (or ANDROID_HOME)," >&2
  echo "       write android/local.properties with sdk.dir=<your sdk>, or run" >&2
  echo "       scripts/install_android_sdk.sh first." >&2
  exit 1
fi

ndk_root="${ANDROID_NDK_ROOT:-${ANDROID_NDK_HOME:-$sdk_root/ndk/$NDK_VERSION}}"
toolchain="$ndk_root/build/cmake/android.toolchain.cmake"
if [[ ! -f "$toolchain" ]]; then
  echo "error: NDK toolchain not found at '$toolchain'." >&2
  echo "       Install pinned NDK $NDK_VERSION via scripts/install_android_sdk.sh" >&2
  echo "       or set ANDROID_NDK_ROOT to your NDK. (sdk.dir was: $sdk_root)" >&2
  exit 1
fi
if [[ "$ANDROID_ABI_VALUE" != "arm64-v8a" ]]; then
  echo "error: Axion M1 supports arm64-v8a only (got ANDROID_ABI=$ANDROID_ABI_VALUE)" >&2
  exit 1
fi

# CMake resolution: $AXION_CMAKE, else the pinned SDK CMake package
# (installed by scripts/install_android_sdk.sh), else cmake on PATH.
CMAKE_BIN="${AXION_CMAKE:-}"
if [[ -z "$CMAKE_BIN" && -x "$sdk_root/cmake/3.22.1/bin/cmake" ]]; then
  CMAKE_BIN="$sdk_root/cmake/3.22.1/bin/cmake"
fi
if [[ -z "$CMAKE_BIN" ]]; then
  CMAKE_BIN="$(command -v cmake || true)"
fi
if [[ -z "$CMAKE_BIN" ]]; then
  echo "error: cmake not found (set AXION_CMAKE or install CMake >= 3.22.1)" >&2
  exit 1
fi
echo ">> Using CMake: $CMAKE_BIN ($("$CMAKE_BIN" --version | head -n1))"

cmake_args=(
  -S . -B "$BUILD_DIR"
  -DCMAKE_TOOLCHAIN_FILE="$toolchain"
  -DANDROID_ABI="$ANDROID_ABI_VALUE"
  -DANDROID_PLATFORM="$ANDROID_PLATFORM_VALUE"
  -DANDROID_STL=c++_static
  -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Debug}"
  -DAXION_BUILD_TESTS=OFF
  -DAXION_BUILD_ANDROID_APP=ON
)
if command -v ninja >/dev/null 2>&1; then
  cmake_args+=(-G Ninja)
fi

echo ">> CMake configure (NDK toolchain, ABI=$ANDROID_ABI_VALUE, STL=c++_static)"
"$CMAKE_BIN" "${cmake_args[@]}"

jobs="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
echo ">> CMake build (target axion_prototype, -j$jobs)"
"$CMAKE_BIN" --build "$BUILD_DIR" --target axion_prototype -j "$jobs"

so_path="$BUILD_DIR/package/$ANDROID_ABI_VALUE/libaxion_prototype.so"
if [[ ! -f "$so_path" ]]; then
  echo "error: expected native library missing at $so_path" >&2
  exit 1
fi
echo ">> Native library built: $so_path"
