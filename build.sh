#!/usr/bin/env bash
# Build PXelementa: the C/GTK3 editor and the C#/GtkSharp settings window.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT/build}"
CC="${CC:-gcc}"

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

echo "==> building the C editor"
"$CC" -std=c11 -O2 -Wall -Wextra -Wno-deprecated-declarations \
    -I"$ROOT/include" \
    $(pkg-config --cflags gtk+-3.0 libpng libwebp) \
    "$ROOT"/src/*.c \
    -o "$BUILD_DIR/pxelementa" \
    $(pkg-config --libs gtk+-3.0 libpng libwebp) -ljpeg -lm
echo "    $BUILD_DIR/pxelementa"

rm -rf "$BUILD_DIR/icons"
cp -r "$ROOT/icons" "$BUILD_DIR/icons"

if [[ "${1:-}" == "--editor-only" ]]; then
    exit 0
fi

if command -v dotnet >/dev/null 2>&1; then
    echo "==> building the C# settings window"
    dotnet build "$ROOT/settings" -c Release -o "$BUILD_DIR/settings" \
        --nologo -v quiet
    rm -rf "$BUILD_DIR/settings/icons"
    cp -r "$ROOT/icons" "$BUILD_DIR/settings/icons"
    echo "    $BUILD_DIR/settings/pxelementa-settings"
else
    echo "warning: dotnet not found; the settings window was not built" >&2
    echo "         install the .NET SDK and re-run ./build.sh" >&2
fi

echo "==> done"
echo "run:      $BUILD_DIR/pxelementa"
echo "settings: open it from the editor header or run $BUILD_DIR/settings/pxelementa-settings"
