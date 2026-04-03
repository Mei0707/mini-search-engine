#!/usr/bin/env bash
# run_valgrind.sh — run the search engine under Valgrind for memory profiling.
# Usage: bash scripts/run_valgrind.sh [--data data/wiki.tsv] [--limit 5000]
set -euo pipefail

BUILD_DIR="build_debug"
BINARY="$BUILD_DIR/search_engine"

if [[ ! -f "$BINARY" ]]; then
  echo "Binary not found. Building in Debug mode …"
  cmake -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Debug .
  cmake --build "$BUILD_DIR" --parallel "$(nproc)"
fi

# Default: 5000 docs for a fast Valgrind run
DATA_FLAG=""
LIMIT_FLAG="--limit 5000"

while [[ $# -gt 0 ]]; do
  case $1 in
    --data)  DATA_FLAG="--data $2"; shift 2 ;;
    --limit) LIMIT_FLAG="--limit $2"; shift 2 ;;
    *) shift ;;
  esac
done

echo "Running under Valgrind (memcheck) …"
echo "(This is slow — expected for profiling)"

valgrind \
  --tool=memcheck \
  --leak-check=full \
  --track-origins=yes \
  --show-leak-kinds=all \
  --error-exitcode=1 \
  "$BINARY" $DATA_FLAG $LIMIT_FLAG <<'EOF'
/search information retrieval
/tf retrieval 0
/exit
EOF

echo "Valgrind run complete."