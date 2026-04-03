#!/usr/bin/env bash
# build.sh — configure and build Mini Search Engine.
# Usage: bash scripts/build.sh [Debug|Release]
set -euo pipefail

BUILD_TYPE="${1:-Release}"
BUILD_DIR="build"

echo "=== Mini Search Engine — Build ==="
echo "  Build type : $BUILD_TYPE"
echo "  Build dir  : $BUILD_DIR"

cmake -B "$BUILD_DIR" \
      -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
      -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
      .

cmake --build "$BUILD_DIR" --parallel "$(nproc 2>/dev/null || sysctl -n hw.logicalcpu)"

echo ""
echo "Build complete. Binaries:"
echo "  $BUILD_DIR/search_engine    — main REPL"
echo "  $BUILD_DIR/benchmark        — performance benchmark"
echo ""
echo "Run tests with:"
echo "  cd $BUILD_DIR && ctest --output-on-failure"