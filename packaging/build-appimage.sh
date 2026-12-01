#!/bin/sh
# Build a self-contained-ish AppImage for PXelementa.
# The editor uses the system GTK3/libpng; the .NET settings app is published
# self-contained so no dotnet runtime is needed.
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
BUILD=${BUILD_DIR:-"$ROOT/build"}
APPDIR="$BUILD/AppDir"
TOOL="$BUILD/tools/appimagetool-x86_64.AppImage"
OUT=${APPIMAGE_OUT:-"$BUILD/PXelementa-x86_64.AppImage"}

printf '==> building editor and settings\n'
"$ROOT/build.sh"

printf '==> publishing self-contained settings app\n'
DOTNET_CLI_HOME=${DOTNET_CLI_HOME:-"$ROOT/.scratch/dotnet-home"}
NUGET_PACKAGES=${NUGET_PACKAGES:-"$HOME/.nuget/packages"}
XDG_RUNTIME_DIR=${XDG_RUNTIME_DIR:-"$ROOT/.scratch/runtime"}
TMPDIR=${TMPDIR:-"$ROOT/.scratch/tmp"}
export DOTNET_CLI_HOME NUGET_PACKAGES XDG_RUNTIME_DIR TMPDIR
mkdir -p "$XDG_RUNTIME_DIR" "$TMPDIR"
chmod 700 "$XDG_RUNTIME_DIR" 2>/dev/null || true
dotnet publish "$ROOT/settings" -c Release -r linux-x64 --self-contained true \
    -p:PublishSingleFile=true -p:IncludeNativeLibrariesForSelfExtract=true \
    -o "$BUILD/publish-settings" --nologo

printf '==> assembling AppDir\n'
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/512x512/apps" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps" \
         "$APPDIR/usr/share/pxelementa/icons"
cp "$BUILD/pxelementa" "$APPDIR/usr/bin/pxelementa"
cp "$BUILD/publish-settings/pxelementa-settings" "$APPDIR/usr/bin/pxelementa-settings"
cp "$ROOT/packaging/AppRun" "$APPDIR/AppRun"
cp "$ROOT/packaging/pxelementa.desktop" "$APPDIR/pxelementa.desktop"
cp "$ROOT/packaging/pxelementa.desktop" "$APPDIR/usr/share/applications/pxelementa.desktop"
cp "$ROOT/icons/pxelementa-app-512.png" "$APPDIR/pxelementa.png"
cp "$ROOT/icons/pxelementa-app-512.png" "$APPDIR/usr/share/icons/hicolor/512x512/apps/pxelementa.png"
cp "$ROOT/icons/pxelementa-app-256.png" "$APPDIR/usr/share/icons/hicolor/256x256/apps/pxelementa.png"
cp "$ROOT"/icons/*.png "$APPDIR/usr/share/pxelementa/icons/"
cp "$ROOT/LICENSE" "$APPDIR/usr/share/pxelementa/LICENSE"

printf '==> fetching appimagetool if needed\n'
if [ ! -x "$TOOL" ]; then
    mkdir -p "$BUILD/tools"
    curl -L --fail --max-time 180 -o "$TOOL" \
        https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-x86_64.AppImage
    chmod +x "$TOOL"
fi

printf '==> creating %s\n' "$OUT"
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 "$TOOL" "$APPDIR" "$OUT"
printf 'ok: %s (%s)\n' "$OUT" "$(du -h "$OUT" | cut -f1)"
