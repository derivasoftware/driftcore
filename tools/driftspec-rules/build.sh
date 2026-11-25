#!/usr/bin/env bash
# Build the comparison tool against a DriftSpec Release build: DS=<driftspec checkout with build/> OUT=<binary>.
set -euo pipefail
DS=${DS:-$HOME/code/driftspec-367b}
OUT=${OUT:-$HOME/.local/share/flota/changes/driftcore/compare}
CORE=$(cd "$(dirname "$0")/../.." && pwd)
B=$DS/build
g++ -std=c++17 -O2 -o "$OUT" \
  -I"$DS/include" -I"$CORE/include" \
  -I"$B/_deps/nlohmann_json-src/include" -I"$B/_deps/tree_sitter-src/lib/include" \
  "$CORE/tools/driftspec-rules/compare.cpp" \
  "$CORE"/src/ds/kind/*.cpp "$CORE"/src/ds/graph/*.cpp "$CORE"/src/ds/rules/*.cpp \
  "$B/libdriftspec.a" "$B/libdriftspec_grammar.a" "$B/libtree_sitter_runtime.a" "$B/_deps/miniz-build/libminiz.a" -lpthread
echo "built $OUT"
