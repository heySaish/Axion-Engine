#!/usr/bin/env bash
# Headless, reproducible Android SDK/NDK install for local/CI/Colab use.
# Installs into $ANDROID_SDK_ROOT (default: $HOME/Android/Sdk or
# $ANDROID_HOME) — never into the repository. Safe to re-run.
#
# Pinned versions — keep in sync with docs/BUILDING.md and CI:
CMDLINE_TOOLS_BUILD="11076708"
PLATFORM_API="${AXION_PLATFORM_API:-34}"
BUILD_TOOLS="${AXION_BUILD_TOOLS:-34.0.0}"
NDK_VERSION="${AXION_NDK_VERSION:-28.2.13676358}"
CMAKE_VERSION="${AXION_CMAKE_VERSION:-3.22.1}"
set -euo pipefail

SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}"
echo ">> Installing Android SDK to: $SDK_ROOT"

if [[ ! -x "$SDK_ROOT/cmdline-tools/latest/bin/sdkmanager" ]]; then
  tmp_dir="$(mktemp -d)"
  trap 'rm -rf "$tmp_dir"' EXIT
  echo ">> Downloading command line tools ($CMDLINE_TOOLS_BUILD)"
  curl -fsSL -o "$tmp_dir/cmdline-tools.zip" \
    "https://dl.google.com/android/repository/commandlinetools-linux-${CMDLINE_TOOLS_BUILD}_latest.zip"
  mkdir -p "$SDK_ROOT/cmdline-tools"
  unzip -q "$tmp_dir/cmdline-tools.zip" -d "$tmp_dir/unzipped"
  mkdir -p "$SDK_ROOT/cmdline-tools/latest"
  cp -r "$tmp_dir/unzipped/cmdline-tools/"* "$SDK_ROOT/cmdline-tools/latest/"
fi

SDKMANAGER="$SDK_ROOT/cmdline-tools/latest/bin/sdkmanager"
echo ">> Accepting licenses"
yes | "$SDKMANAGER" --sdk_root="$SDK_ROOT" --licenses >/dev/null 2>&1 || true

echo ">> Installing packages (platform $PLATFORM_API, build-tools $BUILD_TOOLS, NDK $NDK_VERSION, CMake $CMAKE_VERSION)"
"$SDKMANAGER" --sdk_root="$SDK_ROOT" \
  "platform-tools" \
  "platforms;android-${PLATFORM_API}" \
  "build-tools;${BUILD_TOOLS}" \
  "ndk;${NDK_VERSION}" \
  "cmake;${CMAKE_VERSION}"

echo ">> Done. Export for this shell:"
echo "   export ANDROID_SDK_ROOT=\"$SDK_ROOT\""
echo "   export ANDROID_NDK_ROOT=\"$SDK_ROOT/ndk/$NDK_VERSION\""
echo "   export PATH=\"\$ANDROID_SDK_ROOT/platform-tools:\$PATH\""
