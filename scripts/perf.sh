#!/usr/bin/env bash
# Randomised performance + integrity benchmark for the core modules.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
CC="${CC:-gcc}"
mkdir -p "$BUILD_DIR/perf-artifacts"

"$CC" -std=c11 -O2 -Wall -Wextra -Wno-deprecated-declarations -D_DEFAULT_SOURCE \
    -I"$ROOT/include" \
    $(pkg-config --cflags libpng) \
    "$ROOT/src/image.c" "$ROOT/src/palette.c" "$ROOT/src/tga.c" \
    "$ROOT/src/png.c" "$ROOT/src/pf_noise.c" \
    "$ROOT/tests/perf_core.c" \
    -o "$BUILD_DIR/perf_core" \
    $(pkg-config --libs libpng) -lm

"$BUILD_DIR/perf_core" "$BUILD_DIR/perf-artifacts"
