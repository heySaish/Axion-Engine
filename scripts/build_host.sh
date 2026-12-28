#!/usr/bin/env bash
# Host build + tests (no Android SDK required).
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

BUILD_DIR="${AXION_HOST_BUILD_DIR:-build/host}"
cmake -S . -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Debug}" \
  -DAXION_BUILD_TESTS=ON
cmake --build "$BUILD_DIR" -j "$(nproc 2>/dev/null || echo 2)"
ctest --test-dir "$BUILD_DIR" --output-on-failure
