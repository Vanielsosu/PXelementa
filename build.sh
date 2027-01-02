#!/usr/bin/env bash
# Build PXelementa: native C11/GTK3 pixel-art editor with integrated preferences.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
CC="${CC:-gcc}"
SANITIZE="${SANITIZE:-0}"
EXTRA_CFLAGS="${EXTRA_CFLAGS:-}"
SAN_FLAGS=""
if [ "$SANITIZE" = "1" ]; then
    SAN_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -g"
fi

if ! command -v "$CC" >/dev/null 2>&1; then
    echo "error: C compiler '$CC' not found" >&2
    exit 1
fi
if ! pkg-config --exists gtk+-3.0 libpng libwebp; then
    echo "error: development packages for GTK3, libpng and libwebp are required" >&2
    echo "       (Arch: gtk3 libpng libwebp libjpeg-turbo; Debian/Ubuntu: libgtk-3-dev libpng-dev libwebp-dev libjpeg-dev)" >&2
    exit 1
fi

mkdir -p "$BUILD_DIR"

echo "==> building PXelementa (C11/GTK3)"
"$CC" -std=c11 -O2 -Wall -Wextra -Wno-deprecated-declarations $SAN_FLAGS $EXTRA_CFLAGS \
    -I"$ROOT/include" \
    $(pkg-config --cflags gtk+-3.0 libpng libwebp) \
    "$ROOT"/src/*.c \
    -o "$BUILD_DIR/pxelementa" \
    $(pkg-config --libs gtk+-3.0 libpng libwebp) -ljpeg -lm
echo "    $BUILD_DIR/pxelementa"

rm -rf "$BUILD_DIR/icons"
cp -r "$ROOT/icons" "$BUILD_DIR/icons"

echo "==> done"
echo "run: $BUILD_DIR/pxelementa"
