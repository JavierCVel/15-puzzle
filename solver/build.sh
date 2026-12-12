#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "Building solver.wasm (clang++ --target=wasm32 -O3 -nostdlib)..."
clang++ \
  --target=wasm32 \
  -std=c++17 \
  -O3 \
  -mbulk-memory \
  -fno-exceptions \
  -fno-rtti \
  -nostdlib \
  -Wall -Wextra -Werror \
  -Wl,--no-entry \
  -Wl,--export-dynamic \
  -Wl,--strip-all \
  -Wl,--initial-memory=4194304 \
  -Wl,--max-memory=16777216 \
  -o "$SCRIPT_DIR/solver.wasm" \
  "$SCRIPT_DIR/cpp/bindings.cpp"

BYTES=$(wc -c < "$SCRIPT_DIR/solver.wasm")
echo "Built $SCRIPT_DIR/solver.wasm ($BYTES bytes)"

if [[ "${1:-}" == "--test" ]]; then
  echo "Compiling and running native C++ verification..."
  g++ -std=c++17 -O3 -Wall -Wextra -Werror \
    "$SCRIPT_DIR/cpp/test_native.cpp" \
    -o /tmp/puzzle_solver_test
  /tmp/puzzle_solver_test
  rm -f /tmp/puzzle_solver_test
fi
