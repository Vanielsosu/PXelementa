#!/usr/bin/env bash
# Build and run the dependency-free core test suite.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
CC="${CC:-gcc}"
SANITIZE="${SANITIZE:-0}"
SAN_FLAGS=""
if [ "$SANITIZE" = "1" ]; then
    SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
fi
mkdir -p "$BUILD_DIR/test-artifacts"

"$CC" -std=c11 -O2 -Wall -Wextra $SAN_FLAGS -Wno-deprecated-declarations \
    -I"$ROOT/include" \
    $(pkg-config --cflags gtk+-3.0 libpng) \
    "$ROOT/src/image.c" "$ROOT/src/palette.c" "$ROOT/src/tga.c" \
    "$ROOT/src/png.c" "$ROOT/src/pf_export.c" "$ROOT/src/config.c" "$ROOT/src/i18n.c" \
    "$ROOT/src/pf_noise.c" "$ROOT/src/pf_hotkeys.c" \
    "$ROOT/tests/test_core.c" \
    -o "$BUILD_DIR/test_core" \
    $(pkg-config --libs gtk+-3.0 libpng libwebp) -ljpeg -lm

PXELEMENTA_CONFIG="$BUILD_DIR/test-artifacts/settings.json" "$BUILD_DIR/test_core"

"$CC" -std=c11 -O2 -Wall -Wextra $SAN_FLAGS -Wno-deprecated-declarations \
    -I"$ROOT/include" \
    $(pkg-config --cflags gtk+-3.0 libpng libwebp) \
    "$ROOT/src/image.c" "$ROOT/src/pf_export.c" \
    "$ROOT/tests/test_export.c" \
    -o "$BUILD_DIR/test_export" \
    $(pkg-config --libs gtk+-3.0 libpng libwebp) -ljpeg -lm
"$BUILD_DIR/test_export" "$BUILD_DIR/test-artifacts"

"$CC" -std=c11 -O2 -Wall -Wextra $SAN_FLAGS \
    -I"$ROOT/include" \
    $(pkg-config --cflags glib-2.0) \
    "$ROOT/src/pf_hotkeys.c" "$ROOT/tests/test_hotkeys.c" \
    -o "$BUILD_DIR/test_hotkeys" \
    $(pkg-config --libs glib-2.0)
"$BUILD_DIR/test_hotkeys"

"$CC" -std=c11 -O2 -Wall -Wextra $SAN_FLAGS -Wno-deprecated-declarations -D_DEFAULT_SOURCE \
    -I"$ROOT/include" \
    "$ROOT/src/image.c" "$ROOT/src/palette.c" "$ROOT/src/pf_noise.c" \
    "$ROOT/tests/test_noise.c" \
    -o "$BUILD_DIR/test_noise" -lm
"$BUILD_DIR/test_noise"

"$CC" -std=c11 -O2 -Wall -Wextra $SAN_FLAGS \
    -I"$ROOT/include" \
    "$ROOT/src/image.c" "$ROOT/src/symmetry.c" \
    "$ROOT/tests/test_symmetry.c" \
    -o "$BUILD_DIR/test_symmetry"
"$BUILD_DIR/test_symmetry"
