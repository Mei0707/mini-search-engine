#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
  echo "Usage: $0 <search_engine_binary> <fixture_tsv>" >&2
  exit 2
fi

BINARY="$1"
FIXTURE="$2"

if [[ ! -x "$BINARY" ]]; then
  echo "Binary not found or not executable: $BINARY" >&2
  exit 1
fi

if [[ ! -f "$FIXTURE" ]]; then
  echo "Fixture not found: $FIXTURE" >&2
  exit 1
fi

OUTPUT="$(
  printf '/suggest retr\n/search information retrieval\n/df retrieval\n/tf retrieval 0\n/exit\n' | \
    "$BINARY" --data "$FIXTURE" --top-k 2
)"

echo "$OUTPUT"

grep -q "Indexed 3 documents" <<<"$OUTPUT" || {
  echo "Expected the corpus to load 3 documents" >&2
  exit 1
}

grep -q "Information Retrieval Basics" <<<"$OUTPUT" || {
  echo "Expected search results to include the integration corpus title" >&2
  exit 1
}

grep -q 'Suggestions for "retr"' <<<"$OUTPUT" || {
  echo "Expected autocomplete suggestions for prefix 'retr'" >&2
  exit 1
}

grep -q 'retrieval' <<<"$OUTPUT" || {
  echo "Expected autocomplete to include 'retrieval'" >&2
  exit 1
}

grep -q "DF(retrieval) = 2 / 3 docs" <<<"$OUTPUT" || {
  echo "Expected document frequency output for 'retrieval'" >&2
  exit 1
}

grep -q "TF(retrieval, doc 0) = 3" <<<"$OUTPUT" || {
  echo "Expected term frequency output for doc 0" >&2
  exit 1
}

grep -q "Goodbye!" <<<"$OUTPUT" || {
  echo "Expected the REPL to exit cleanly" >&2
  exit 1
}
