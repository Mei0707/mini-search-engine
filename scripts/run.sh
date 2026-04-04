#!/usr/bin/env bash
# run.sh — build the engine if needed, then launch it.
# Usage:
#   bash scripts/run.sh
#   bash scripts/run.sh --data data/wiki.tsv --limit 5000
#   bash scripts/run.sh --build-type Debug -- --ai --top-k 5
set -euo pipefail

BUILD_TYPE="Release"
BUILD_DIR="build"
ENGINE_ARGS=()

find_cmake() {
  if command -v cmake >/dev/null 2>&1; then
    command -v cmake
    return 0
  fi

  local user_cmake
  user_cmake="$(python3 -m site --user-base 2>/dev/null)/bin/cmake"
  if [[ -x "$user_cmake" ]]; then
    echo "$user_cmake"
    return 0
  fi

  return 1
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --build-type)
      BUILD_TYPE="${2:-}"
      shift 2
      ;;
    --build-dir)
      BUILD_DIR="${2:-}"
      shift 2
      ;;
    --help)
      cat <<'EOF'
Usage:
  bash scripts/run.sh
  bash scripts/run.sh --data data/wiki.tsv --limit 5000
  bash scripts/run.sh --build-type Debug -- --ai --top-k 5

Options:
  --build-type <type>   CMake build type (default: Release)
  --build-dir <dir>     Build output directory (default: build)
  --                    Pass the remaining flags directly to search_engine

Any unknown arguments before `--` are forwarded to search_engine as well.
EOF
      exit 0
      ;;
    --)
      shift
      ENGINE_ARGS+=("$@")
      break
      ;;
    *)
      ENGINE_ARGS+=("$1")
      shift
      ;;
  esac
done

CMAKE_BIN="$(find_cmake)" || {
  echo "Error: cmake not found in PATH and no user install was detected." >&2
  echo "Install CMake first, or add it to PATH." >&2
  exit 1
}

ENGINE_BIN="$BUILD_DIR/search_engine"

if [[ ! -x "$ENGINE_BIN" ]]; then
  echo "search_engine not built yet. Building $BUILD_TYPE ..."
  "$CMAKE_BIN" -B "$BUILD_DIR" \
               -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
               -DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
               .
  "$CMAKE_BIN" --build "$BUILD_DIR" --parallel "$(nproc 2>/dev/null || sysctl -n hw.logicalcpu)"
fi

if [[ ${#ENGINE_ARGS[@]} -gt 0 ]]; then
  exec "$ENGINE_BIN" "${ENGINE_ARGS[@]}"
else
  exec "$ENGINE_BIN"
fi
