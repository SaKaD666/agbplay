#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$SCRIPT_DIR/build"

cmake -S "$SCRIPT_DIR" -B "$BUILD_DIR" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS_RELEASE="-O3 -DNDEBUG -march=native" \
    -DCMAKE_C_FLAGS_RELEASE="-O3 -DNDEBUG -march=native" \
    -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON

cmake --build "$BUILD_DIR" --target agbplay -j"$(nproc)"
